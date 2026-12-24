"""Lift matching N64 C into host C that operates on guest memory.

The recovered source is the input; nothing under src/n64 is edited. Every
object keeps its O32 layout and guest address. Pointers are guest words,
loads and stores go through the machine's checked big-endian accessors and
address-taken locals live in a frame on the guest stack. Calls to functions
that are not lifted, or not live at run time, enter the interpreter with the
O32 convention. Anything outside the supported subset is rejected with a
reason; the interpreter keeps executing those functions.

ROOT is the matching tree: src/n64 and config. RULES is the game's folder for
what the source cannot give. README.md describes its files.

Usage: lift.py ROOT RULES OUTDIR [--report FILE] [--cache DIR]
"""
import argparse
import contextlib
import csv
import hashlib
import json
import os
import pickle
import re
import subprocess
import sys
from pathlib import Path

import pycparser
from pycparser import c_ast, c_parser

VERSION = 1
SAVE_AREA = 40  # $s0-$s7, $fp and $ra at the top of an O32 frame


class Unsupported(Exception):
    pass


def need(cond, reason):
    if not cond:
        raise Unsupported(reason)


# ---------------------------------------------------------------- types

class Type:
    pass


class Void(Type):
    def __repr__(self):
        return "void"


class Int(Type):
    def __init__(self, size, signed):
        self.size, self.signed = size, signed

    def __repr__(self):
        return ("s" if self.signed else "u") + str(self.size * 8)


class Flt(Type):
    def __init__(self, size):
        self.size = size

    def __repr__(self):
        return "f" + str(self.size * 8)


class Ptr(Type):
    def __init__(self, to):
        self.to = to

    def __repr__(self):
        return f"*{self.to!r}"


class Arr(Type):
    def __init__(self, of, n):
        self.of, self.n = of, n


class Fn(Type):
    def __init__(self, ret, params, varargs):
        self.ret, self.params, self.varargs = ret, params, varargs


class Field:
    def __init__(self, name, t, offset, bits=None):
        self.name, self.t, self.offset, self.bits = name, t, offset, bits  # bits = (shift, width)


class Rec(Type):
    def __repr__(self):
        return ("union " if self.union else "struct ") + str(self.tag)

    def __init__(self, tag, union):
        self.tag, self.union, self.fields, self.size, self.align, self.complete = tag, union, [], 0, 1, False

    def field(self, name):
        for f in self.fields:
            if f.name == name:
                return [f]
            if f.name is None and isinstance(f.t, Rec):
                inner = f.t.field(name)
                if inner:
                    return [f] + inner
        return None


S8, U8, S16, U16, S32, U32, S64, U64 = (Int(1, True), Int(1, False), Int(2, True), Int(2, False),
                                       Int(4, True), Int(4, False), Int(8, True), Int(8, False))
F32, F64, VOID = Flt(4), Flt(8), Void()


def size(t):
    if isinstance(t, (Int, Flt)):
        return t.size
    if isinstance(t, (Ptr, Fn)):
        return 4
    if isinstance(t, Arr):
        need(t.n is not None, "incomplete array")
        return t.n * size(t.of)
    if isinstance(t, Rec):
        need(t.complete, f"incomplete struct {t.tag}")
        return t.size
    raise Unsupported("size of void")


def align(t):
    if isinstance(t, (Int, Flt)):
        return t.size
    if isinstance(t, Ptr):
        return 4
    if isinstance(t, Arr):
        return align(t.of)
    if isinstance(t, Rec):
        return t.align
    return 1


def scalar(t):
    return isinstance(t, (Int, Flt, Ptr))


def arith(t):
    return isinstance(t, (Int, Flt))


def ctype(t):
    if isinstance(t, Int):
        return ("int%d_t" if t.signed else "uint%d_t") % (t.size * 8)
    if isinstance(t, Flt):
        return "float" if t.size == 4 else "double"
    if isinstance(t, Ptr):
        return "Word"
    if isinstance(t, Void):
        return "void"
    raise Unsupported(f"no host type for {t!r}")


def decay(t):
    if isinstance(t, Arr):
        return Ptr(t.of)
    if isinstance(t, Fn):
        return Ptr(t)
    return t


def promote(t):
    if isinstance(t, Int) and t.size < 4:
        return S32
    return t


def common(a, b):
    if isinstance(a, Flt) or isinstance(b, Flt):
        return F64 if any(isinstance(t, Flt) and t.size == 8 for t in (a, b)) else F32
    a, b = promote(a), promote(b)
    if a.size != b.size:
        return a if a.size > b.size else b
    if not a.signed or not b.signed:
        return Int(a.size, False)
    return a


# ---------------------------------------------------------------- environment

ASM = re.compile(r'__asm__\s*(?:__volatile__\s*)?\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)')


BINDING = re.compile(r'(\w+)(\s*)__asm__\s*\("\$(\w+)"\)')
LABELS = re.compile(r'(?<=[{,])(\s*)&&(\w+)')


def statement_end(text, at):
    depth = 0
    for i in range(at, len(text)):
        if text[i] in "({[":
            depth += 1
        elif text[i] in ")}]":
            depth -= 1
        elif text[i] == ";" and depth <= 0:
            return i + 1
    raise Unsupported("declaration end")


def operands(text):
    """Constraint and expression pairs of one operand list."""
    out, at = [], 0
    while True:
        m = re.compile(r'\s*,?\s*"([^"]*)"\s*\(').match(text, at)
        if not m:
            return out
        depth, i = 1, m.end()
        while depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        out.append((m.group(1), text[m.end():i - 1].strip()))
        at = i


def asm_markers(text, leftovers):
    """Turn the asm of the matching sources into plain marker calls.

    A register binding is remembered after its declaration. A statement that
    only constrains the compiler becomes nothing. An output tied to another
    input is an assignment. Any other output keeps what the register or stack
    slot already held, which `leftovers` lists per statement."""
    at = 0
    while True:
        m = BINDING.search(text, at)
        if not m:
            break
        end = statement_end(text, m.end())
        reg = {"sp": "29", "fp": "30"}.get(m.group(3), m.group(3) if m.group(3).isdigit() else "0")
        mark = f" __lift_bind({m.group(1)}, {reg});"
        text = text[:m.end(1)] + text[m.end():end] + mark + text[end:]
        at = m.end(1)

    def repl(m):
        parts = m.group(1).strip().split(":")
        outputs = operands(parts[1]) if len(parts) > 1 else []
        inputs = operands(parts[2]) if len(parts) > 2 else []
        kept, assigned = [], ""
        for k, (constraint, expr) in enumerate(outputs):
            if constraint.startswith("+"):
                continue
            tied = [e for c, e in inputs if c.strip("%") == str(k)]
            if not tied:
                kept.append(expr)
            elif tied[0] != expr:
                assigned += f", {expr} = ({tied[0]})"
        leftovers.append(kept)
        return f"__lift_asm({len(leftovers) - 1}{assigned})"
    text = ASM.sub(repl, text)
    # GNU label tables and jumps through them.
    text = LABELS.sub(r"\1__lift_label_\2", text)
    return re.sub(r"\bgoto\s*\*\s*(\w+)\s*\[([^;\]]*)\]\s*;", r"__lift_goto(\1, \2);", text)


class Env:
    def __init__(self, ast, compiler):
        self.typedefs, self.tags, self.enums = {}, {}, {}
        self.functions, self.globals, self.defined, self.defs = {}, {}, set(), {}
        self.compiler = compiler
        for ext in ast.ext:
            if isinstance(ext, c_ast.FuncDef):
                t = self.resolve(ext.decl.type)
                self.functions[ext.decl.name] = t
                self.defs.setdefault(ext.decl.name, []).append(ext)
            elif isinstance(ext, c_ast.Typedef):
                self.typedefs[ext.name] = self.resolve(ext.type)
            elif isinstance(ext, c_ast.Decl):
                t = self.resolve(ext.type)
                if ext.name is None:
                    continue
                if isinstance(t, Fn):
                    self.functions[ext.name] = t
                else:
                    if ext.name in self.globals and isinstance(t, Arr) and t.n is None:
                        t = self.globals[ext.name]
                    self.globals[ext.name] = t
                    if "extern" not in ext.storage:
                        self.defined.add(ext.name)

    # Type names -------------------------------------------------------
    def base(self, names):
        names = [n for n in names if n not in ("const", "volatile")]
        if names in (["void"],):
            return VOID
        if names == ["float"]:
            return F32
        if names in (["double"], ["long", "double"]):
            return F64
        if len(names) == 1 and names[0] in self.typedefs:
            return self.typedefs[names[0]]
        unsigned = "unsigned" in names
        core = [n for n in names if n not in ("signed", "unsigned", "int")]
        if core == ["char"]:
            if "signed" in names:
                return S8
            if unsigned:
                return U8
            return U8 if self.compiler == "ido" else S8
        if core == ["short"]:
            return U16 if unsigned else S16
        if core in ([], ["long"]):
            return U32 if unsigned else S32
        if core == ["long", "long"]:
            return U64 if unsigned else S64
        raise Unsupported(f"type {' '.join(names)}")

    def record(self, node):
        union = isinstance(node, c_ast.Union)
        key = ("union " if union else "struct ") + (node.name or f"anon{id(node)}")
        rec = self.tags.get(key)
        if rec is None:
            rec = self.tags[key] = Rec(node.name, union)
        if node.decls is None or rec.complete:
            return rec
        offset = bitpos = 0
        rec.align = 1
        for d in node.decls:
            t = self.resolve(d.type)
            a = align(t)
            if d.bitsize is not None:
                width = self.const(d.bitsize)
                unit = size(t) * 8
                rec.align = max(rec.align, a)
                if width == 0:
                    bitpos = -(-bitpos // unit) * unit
                    continue
                if bitpos // unit != (bitpos + width - 1) // unit:
                    bitpos = -(-bitpos // unit) * unit
                start = bitpos // unit * unit // 8
                rec.fields.append(Field(d.name, t, start, (unit - (bitpos % unit) - width, width)))
                bitpos += width
                if union:
                    rec.size = max(rec.size, size(t))
                    bitpos = 0
                else:
                    rec.size = max(rec.size, -(-bitpos // 8))
                continue
            if union:
                rec.fields.append(Field(d.name, t, 0))
                rec.size = max(rec.size, size(t) if not (isinstance(t, Arr) and t.n is None) else 0)
            else:
                offset = -(-max(-(-bitpos // 8), rec.size) // a) * a
                rec.fields.append(Field(d.name, t, offset))
                n = 0 if isinstance(t, Arr) and t.n is None else size(t)
                rec.size = offset + n
                bitpos = rec.size * 8
            rec.align = max(rec.align, a)
        rec.size = -(-rec.size // rec.align) * rec.align
        rec.complete = True
        return rec

    def enum(self, node):
        values = []
        if node.values:
            value = 0
            for e in node.values.enumerators:
                if e.value is not None:
                    value = self.const(e.value)
                self.enums[e.name] = value
                values.append(value)
                value += 1
        if self.compiler == "gcc" and values and min(values) >= 0:
            return U32
        return S32

    def resolve(self, node):
        if isinstance(node, c_ast.TypeDecl):
            return self.resolve(node.type)
        if isinstance(node, c_ast.IdentifierType):
            return self.base(node.names)
        if isinstance(node, (c_ast.Struct, c_ast.Union)):
            return self.record(node)
        if isinstance(node, c_ast.Enum):
            return self.enum(node)
        if isinstance(node, c_ast.PtrDecl):
            return Ptr(self.resolve(node.type))
        if isinstance(node, c_ast.ArrayDecl):
            n = None if node.dim is None else self.const(node.dim)
            # Layout assertions use a negative size; a failure means the O32
            # model disagrees with the source, so nothing in the unit lifts.
            need(n is None or n >= 0, "layout assertion failed")
            return Arr(self.resolve(node.type), n)
        if isinstance(node, c_ast.FuncDecl):
            ret = self.resolve(node.type)
            params, varargs = [], False
            if node.args is None:
                return Fn(ret, None, False)
            for p in node.args.params:
                if isinstance(p, c_ast.EllipsisParam):
                    varargs = True
                    continue
                t = self.resolve(p.type)
                if isinstance(t, Void):
                    continue
                params.append(decay(t))
            return Fn(ret, params, varargs)
        if isinstance(node, c_ast.Typename):
            return self.resolve(node.type)
        if isinstance(node, c_ast.Decl):
            return self.resolve(node.type)
        raise Unsupported(f"type node {type(node).__name__}")

    # Integer constant expressions --------------------------------------
    def const(self, n):
        if isinstance(n, c_ast.Constant):
            return literal(n)[0]
        if isinstance(n, c_ast.ID):
            need(n.name in self.enums, f"constant {n.name}")
            return self.enums[n.name]
        if isinstance(n, c_ast.UnaryOp):
            if n.op == "sizeof":
                return size(self.resolve(n.expr)) if isinstance(n.expr, c_ast.Typename) else None
            v = self.const(n.expr)
            return {"-": -v, "+": v, "~": ~v, "!": int(not v)}[n.op]
        if isinstance(n, c_ast.BinaryOp):
            a, b = self.const(n.left), self.const(n.right)
            ops = {"+": a + b, "-": a - b, "*": a * b, "<<": a << b if b >= 0 else 0, ">>": a >> b if b >= 0 else 0,
                   "&": a & b, "|": a | b, "^": a ^ b, "<": int(a < b), ">": int(a > b), "<=": int(a <= b),
                   ">=": int(a >= b), "==": int(a == b), "!=": int(a != b), "&&": int(bool(a and b)),
                   "||": int(bool(a or b))}
            if n.op in ("/", "%"):
                need(b != 0, "constant division by zero")
                q = abs(a) // abs(b) * (1 if (a >= 0) == (b >= 0) else -1)
                return q if n.op == "/" else a - q * b
            return ops[n.op]
        if isinstance(n, c_ast.TernaryOp):
            return self.const(n.iftrue) if self.const(n.cond) else self.const(n.iffalse)
        if isinstance(n, c_ast.Cast):
            v = self.const(n.expr)
            t = self.resolve(n.to_type)
            if isinstance(t, Int):
                v &= (1 << t.size * 8) - 1
                if t.signed and v >> (t.size * 8 - 1):
                    v -= 1 << t.size * 8
            return v
        raise Unsupported(f"constant {type(n).__name__}")


def literal(n):
    v = n.value
    if n.type == "char":
        body = v[1:-1]
        esc = {"\\n": 10, "\\t": 9, "\\0": 0, "\\\\": 92, "\\'": 39, '\\"': 34, "\\r": 13}
        if body in esc:
            return esc[body], S32
        need(len(body) == 1, f"character {v}")
        return ord(body), S32
    need(n.type in ("int", "unsigned int", "long int", "unsigned long int", "long long int",
                    "unsigned long long int"), f"literal {v}")
    text = v.rstrip("uUlL")
    suffix = v[len(text):].lower()
    value = int(text, 0) if not re.fullmatch(r"0[0-7]+", text) else int(text, 8)
    # C89 (gnu89) with 32-bit long: every unsuffixed constant below 2^32 is
    # int, long or unsigned long; long long needs a suffix or a larger value.
    if "ll" in suffix:
        return value, U64 if "u" in suffix or value >= 1 << 63 else S64
    if value < 1 << 31 and "u" not in suffix:
        return value, S32
    if value < 1 << 32:
        return value, U32
    return value, U64 if "u" in suffix or value >= 1 << 63 else S64


# ---------------------------------------------------------------- values

class V:
    """Lowered expression. lv is None, ('var', name), ('mem', addr) or
    ('bit', addr, shift, width)."""
    def __init__(self, code, t, lv=None, pre=(), calls=0, impure=False, reads=False, late=False):
        self.code, self.t, self.lv, self.pre = code, t, lv, list(pre)
        self.calls, self.impure, self.reads = calls, impure, reads
        self.late = late  # evaluating the code itself has side effects
        self.node = None  # the expression whose memory this is


def merge(*vs):
    pre = []
    for v in vs:
        pre += v.pre
    return pre


def wrap(pre, code):
    return f"({', '.join(pre + [code])})" if pre else code


LOAD = {"s8": "(int8_t)byte_at(s, {})", "u8": "(uint8_t)byte_at(s, {})", "s16": "(int16_t)half_at(s, {})",
        "u16": "(uint16_t)half_at(s, {})", "s32": "(int32_t)word_at(s, {})", "u32": "word_at(s, {})",
        "s64": "(int64_t)lift_ld64(s, {})", "u64": "lift_ld64(s, {})", "f32": "real32(word_at(s, {}))",
        "f64": "lift_ldf64(s, {})"}
STORE = {"s8": "lift_s8", "u8": "lift_u8", "s16": "lift_s16", "u16": "lift_u16", "s32": "lift_s32",
         "u32": "lift_u32", "s64": "lift_s64", "u64": "lift_u64", "f32": "lift_f32", "f64": "lift_f64"}


def key(t):
    return "u32" if isinstance(t, Ptr) else repr(t)


# ---------------------------------------------------------------- function lowering

class Lowerer:
    def __init__(self, unit, env, program, name, node, scope, caller=None, site=""):
        self.unit, self.env, self.p, self.name, self.node, self.scope = unit, env, program, name, node, scope
        # An inlined helper is lowered once per call site. Its memory locals
        # belong to the frame of the function that contains it.
        self.caller, self.root = caller, caller.root if caller else self
        self.tag = f"{caller.tag}_{site}_{name}" if caller else f"{scope}_{name}"
        self.path = f"{caller.path}{site}/" if caller else ""
        self.sites = {}
        self.targets, self.inlined = {}, []  # what each call point calls
        self.statics = 0
        self.ft = env.resolve(node.decl.type)
        self.temps, self.frame, self.calls_out, self.scopes = [], 0, 0, []
        self.points, self.kinds = {}, {}    # see point()
        # The branches and loop bodies around the code being lowered. A point
        # has run before a later one if its list starts the other's.
        self.region = [*(caller.region if caller else ()), 0]
        self.branches, self.regions = 0, {}
        self.slots, self.variables = [], []
        self.taken = set()
        self.labels = {}
        self.bound = set()   # locals that start with a leftover register
        notes = program.notes.get((scope, name), {})
        self.mirrored = {}   # host variable -> register other code reads
        self.uncertain, self.watched, self.known, self.flags = [], [], {}, []
        self.copies = {}     # local -> the leftover register it starts as a copy of
        self.places = {v: place for v, place in notes.items() if not place.startswith(("$", ">$"))}
        self.inherit = {v: int(place[1:]) for v, place in notes.items() if place.startswith("$")}
        self.publish = {v: int(place[2:]) for v, place in notes.items() if place.startswith(">$")}
        self.constants = program.constants.get((scope, name), {}) # register -> what the original keeps there
        self.kept = {e for v in marker_indices(node.body) for e in program.leftovers[unit][v]}
        self.arrays = False
        self.pauses = dict(reversed(program.pauses.get((scope, name), [])))
        self.reads = []      # (variable, register or -(place below sp), bytes)
        self.extent = 0      # placed locals reach this far below the entry sp
        self.homes = []      # (place below sp, bytes) of each of them
        self.guest_calls = False
        self.callees = set()
        self.indirect = False
        self.stores = False

    # Locals ----------------------------------------------------------
    def find(self, name):
        for sc in reversed(self.scopes):
            if name in sc:
                return sc[name]
        return None

    def temp(self, t):
        name = f"t{len(self.temps)}"
        self.temps.append((name, t))
        return name

    def slot(self, t):
        a = max(align(t), 4) if size(t) >= 4 else align(t)
        r = self.root
        off = -(-r.frame // a) * a
        r.frame = off + size(t)
        r.slots.append((off, size(t)))
        return len(r.slots) - 1

    def mark_taken(self, node):
        class Visitor(c_ast.NodeVisitor):
            def __init__(self, out):
                self.out = out

            def visit_UnaryOp(self, n):
                if n.op == "&":
                    target = n.expr
                    while isinstance(target, (c_ast.StructRef, c_ast.ArrayRef)) and not (
                            isinstance(target, c_ast.StructRef) and target.type == "->"):
                        target = target.name
                    if isinstance(target, c_ast.ID):
                        self.out.add(target.name)
                self.generic_visit(n)
        Visitor(self.taken).visit(node)

    def declare(self, name, t, mem=None):
        if mem is None:
            mem = name in self.taken or name in self.places or isinstance(t, (Arr, Rec))
        if mem:
            self.arrays |= isinstance(t, Arr)
            place = self.places.get(name, "dead")
            if place == "dead":
                entry = ("mem", f"(fp + @@S{self.slot(t)}@@u)", t)
            else:
                m = re.fullmatch(r"(>?)sp-(\d+)(?::(\d+))?", place)
                need(m, f"place of {name}")
                below, known = int(m[2]), int(m[3] or size(t))
                need(below >= size(t) >= known and below % align(t) == 0, f"place of {name}")
                self.extent = max(self.extent, below)
                self.homes.append((below, size(t)))
                if not m[1]:
                    self.reads.append((name, -below, known))
                entry = ("mem", f"(ep - {below}u)", t)
        else:
            need(scalar(t), f"local {name}")
            entry = ("var", f"v_{name}_{len(self.temps)}", t)
            self.temps.append((entry[1], t))
            self.variables.append(entry[1])
            if name in self.uncertain or name in self.watched or name in self.copies:
                self.known[entry[1]] = f"k_{name}_{len(self.temps)}"
                self.flags.append(self.known[entry[1]])
            if name in self.publish:
                self.mirrored[entry[1]] = self.publish[name]
        self.scopes[-1][name] = entry
        return entry

    # Addresses --------------------------------------------------------
    def global_address(self, name):
        addr = self.p.address(name, self.scope)
        need(addr is not None, f"no address for {name}")
        return addr

    # Points --------------------------------------------------------------
    def point(self, node, kind, t, code=""):
        """Mark where a value exists, for layouts.tsv.

        Points are numbered per kind in order of first use, so they survive
        renaming. Program.points() turns each mark into nothing, a trace
        call, or the register writes that the function's layout asks for.
        Kinds: x write of a scalar local, l load, a address of memory, v other
        value, w result of an update before it is narrowed, t cast, b before a call with its arguments ready, c its result, r the same before it is narrowed,
        s start of a statement, e entry."""
        if not isinstance(t, Void) and (not scalar(t) or size(t) > 4):
            return code
        at = (id(node), kind)
        if at not in self.points:
            self.kinds[kind] = self.kinds.get(kind, -1) + 1
            self.points[at] = f"{kind}{self.kinds[kind]}"
            self.root.regions[self.path + self.points[at]] = list(self.region)
        return f"\x01{self.path}{self.points[at]}:{ctype(t)}\x02{code}\x03"

    @contextlib.contextmanager
    def branch(self):
        """Code that may be skipped."""
        outer = self.region
        self.branches += 1
        self.region = [*outer, self.branches]
        yield
        self.region = outer

    # Expressions -------------------------------------------------------
    def rv(self, v):
        """Value of an expression after lvalue conversion and decay."""
        if isinstance(v.t, Arr):
            need(v.lv and v.lv[0] == "mem", "array value")
            return V(v.lv[1], Ptr(v.t.of), None, v.pre, v.calls, v.impure, v.reads, v.late)
        if isinstance(v.t, Fn):
            need("@@NOADDR" not in v.code, f"no address for {v.lv[1] if v.lv else 'function'}")
            return V(v.code, Ptr(v.t), None, v.pre, v.calls, v.impure, v.reads, v.late)
        if v.lv is None or v.lv[0] == "var":
            return V(v.code, v.t, None, v.pre, v.calls, v.impure, v.reads, v.late)
        if v.lv[0] == "mem":
            need(scalar(v.t), f"aggregate value {v.t!r}")
            code = LOAD[key(v.t)].format(v.lv[1])
            if v.node is not None:
                code = self.point(v.node, "l", v.t, code)
            return V(code, v.t, None, v.pre, v.calls, v.impure, True, v.late)
        if v.lv[0] == "bit":
            _, addr, shift, width = v.lv
            unit = LOAD[key(Int(v.t.size, False))].format(addr)
            bits = v.t.size * 8
            if v.t.signed:
                code = f"(({ctype(promote(v.t))})((int32_t)((uint32_t){unit} << {32 - shift - width}) >> {32 - width}))"
            else:
                code = f"(({ctype(promote(v.t))})(((uint32_t){unit} >> {shift}) & {hex((1 << width) - 1)}u))"
            need(bits <= 32, "wide bitfield")
            # Narrower than int: the field promotes to int, signed or not.
            t = S32 if width < 32 else v.t
            code = f"(({ctype(t)}){code})"
            if v.node is not None:
                code = self.point(v.node, "l", t, code)
            return V(code, t, None, v.pre, v.calls, v.impure, True, v.late)
        raise Unsupported("value")

    def floated(self, v, t):
        """An operand of type t. The one conversion that a C cast does not repeat."""
        return self.convert(v, t) if isinstance(t, Flt) and isinstance(v.t, Int) and not v.t.signed and v.t.size == 4 else v

    def convert(self, v, t):
        """Convert an rvalue to t with O32 GCC semantics."""
        f = v.t
        if isinstance(t, Void):
            return V(f"(void)({v.code})", VOID, None, v.pre, v.calls, v.impure, v.reads, v.late)
        need(scalar(t), f"conversion to {t!r}")
        need(scalar(f), f"conversion from {f!r}")
        if isinstance(t, Flt):
            if isinstance(f, Int) and not f.signed and f.size == 4:
                # IDO rounds twice: it converts as signed and then adds 2^32.
                code = f"lift_u2f({v.code})" if self.env.compiler == "ido" and t.size == 4 else f"(({ctype(t)})(double)({v.code}))"
            elif isinstance(f, Int) and f.size == 8:
                raise Unsupported("64-bit integer to float")
            else:
                need(not isinstance(f, Ptr), "pointer to float")
                code = f"(({ctype(t)})({v.code}))"
        elif isinstance(f, Flt):
            need(isinstance(t, Int) and t.size <= 4, "float to wide integer")
            helper = "lift_f2u" if not t.signed and t.size == 4 else "lift_f2i"
            code = f"(({ctype(t)}){helper}(s, (double)({v.code})))"
        else:
            if isinstance(t, Ptr) or (isinstance(t, Int) and t.size == 4 and isinstance(f, Ptr)):
                code = f"((Word)({v.code}))"
            else:
                code = f"(({ctype(t)})({v.code}))"
        return V(code, t, None, v.pre, v.calls, v.impure, v.reads, v.late)

    def truth(self, v):
        v = self.rv(v)
        need(scalar(v.t), "condition")
        return V(f"(({v.code}) != 0)", S32, None, v.pre, v.calls, v.impure, v.reads, v.late)

    def combine(self, a, b):
        self.sequence([a, b])
        return merge(a, b), a.calls + b.calls, a.impure or b.impure, a.reads or b.reads

    def sequence(self, values):
        """Give several operands with side effects GCC's order. Calls run
        first, left to right (preexpand_calls); their results are already in
        temporaries. A value that is itself a store, such as an assignment,
        is evaluated in its turn."""
        if sum(v.impure for v in values) < 2:
            return
        for v in values:
            if v.late:
                tmp = self.temp(v.t)
                v.pre.append(f"{tmp} = {v.code}")
                v.code, v.late = tmp, False

    def ex(self, n):
        meth = getattr(self, "ex_" + type(n).__name__, None)
        need(meth is not None, f"expression {type(n).__name__}")
        v = meth(n)
        if v.lv is None and scalar(v.t):
            if isinstance(n, (c_ast.BinaryOp, c_ast.UnaryOp, c_ast.TernaryOp)):
                v.code = self.point(n, "v", v.t, v.code)
            elif isinstance(n, c_ast.Cast):
                v.code = self.point(n, "t", v.t, v.code)
        elif v.lv and v.lv[0] in ("mem", "bit") and v.node is None:
            v.node = n
            if not re.fullmatch(r"\(?(0x[0-9a-f]+|fp \+ @@S\d+@@|ep - \d+)u\)?", v.lv[1]):
                v.lv = (v.lv[0], self.point(n, "a", U32, v.lv[1]), *v.lv[2:])
        return v

    def ex_Constant(self, n):
        if n.type in ("float", "double"):
            text = n.value
            t = F32 if text.lower().endswith("f") else F64
            need(not text.lower().endswith("l"), "long double literal")
            return V(f"({text})", t)
        need(n.type != "string", "string literal")
        value, t = literal(n)
        if t.size == 8:
            return V(f"(({ctype(t)}){value}{'u' if not t.signed else ''}LL)", t)
        return V(f"(({ctype(t)}){value}{'u' if not t.signed else ''})", t)

    def ex_ID(self, n):
        local = self.find(n.name)
        if local:
            kind, ref, t = local
            if kind == "var":
                return V(self.read(ref, t), t, ("var", ref))
            if kind == "global":
                return V("", t, ("mem", f"0x{self.global_address(ref):08x}u"))
            return V("", t, ("mem", ref))
        if n.name in self.env.enums:
            return V(f"((int32_t){self.env.enums[n.name]})", S32)
        if n.name in self.env.functions and n.name not in self.env.globals:
            addr = self.p.address(n.name, self.scope)
            code = f"0x{addr:08x}u" if addr is not None else f"@@NOADDR {n.name}@@"
            return V(code, self.env.functions[n.name], ("fn", n.name))
        need(n.name in self.env.globals, f"undeclared {n.name}")
        t = self.env.globals[n.name]
        addr = f"0x{self.global_address(n.name):08x}u"
        return V("", t, ("mem", addr))

    def ex_Cast(self, n):
        t = self.env.resolve(n.to_type)
        v = self.rv(self.ex(n.expr))
        return self.convert(v, t)

    def ex_UnaryOp(self, n):
        op = n.op
        if op == "sizeof":
            if isinstance(n.expr, c_ast.Typename):
                t = self.env.resolve(n.expr)
            else:
                t = self.ex(n.expr).t
            return V(f"((uint32_t){size(t)}u)", U32)
        if op == "&":
            v = self.ex(n.expr)
            if v.lv and v.lv[0] == "fn":
                need("@@NOADDR" not in v.code, f"no address for {v.lv[1]}")
                return V(v.code, Ptr(v.t), None, v.pre)
            need(v.lv and v.lv[0] == "mem", "address of non-memory")
            return V(f"((Word){v.lv[1]})", Ptr(v.t), None, v.pre, v.calls, v.impure, v.reads, v.late)
        if op == "*":
            v = self.rv(self.ex(n.expr))
            need(isinstance(v.t, Ptr), "dereference of non-pointer")
            if isinstance(v.t.to, Fn):
                return V(v.code, v.t.to, ("fnptr", v.code), v.pre, v.calls, v.impure, v.reads, v.late)
            return V("", v.t.to, ("mem", f"({v.code})"), v.pre, v.calls, v.impure, v.reads, v.late)
        if op in ("++", "--", "p++", "p--"):
            return self.incdec(n.expr, op.strip("p"), op.startswith("p"))
        v = self.rv(self.ex(n.expr))
        if op == "!":
            need(scalar(v.t), "!")
            return V(f"(!({v.code}))", S32, None, v.pre, v.calls, v.impure, v.reads, v.late)
        need(arith(v.t), f"unary {op}")
        t = promote(v.t)
        if op == "-":
            return V(f"(({ctype(t)})-({ctype(t)})({v.code}))" if isinstance(t, Int) else f"(-({v.code}))",
                     t, None, v.pre, v.calls, v.impure, v.reads, v.late)
        if op == "+":
            return V(f"(({ctype(t)})({v.code}))", t, None, v.pre, v.calls, v.impure, v.reads, v.late)
        if op == "~":
            need(isinstance(t, Int), "~ float")
            return V(f"(({ctype(t)})~({ctype(t)})({v.code}))", t, None, v.pre, v.calls, v.impure, v.reads, v.late)
        raise Unsupported(f"unary {op}")

    def arith_op(self, op, a, b):
        """Both rvalues. Returns (code, type)."""
        ta, tb = a.t, b.t
        if op in ("+", "-") and isinstance(ta, Ptr) and isinstance(tb, Int):
            k = size(ta.to) if not isinstance(ta.to, Void) else 1
            return f"((Word)(({a.code}) {op} (Word)({b.code}) * {k}u))", ta
        if op == "+" and isinstance(tb, Ptr) and isinstance(ta, Int):
            k = size(tb.to) if not isinstance(tb.to, Void) else 1
            return f"((Word)(({b.code}) + (Word)({a.code}) * {k}u))", tb
        if op == "-" and isinstance(ta, Ptr) and isinstance(tb, Ptr):
            k = size(ta.to) if not isinstance(ta.to, Void) else 1
            return f"((int32_t)(({a.code}) - ({b.code})) / {k})", S32
        need(arith(ta) and arith(tb), f"operands of {op}")
        if op in ("<<", ">>"):
            need(isinstance(ta, Int) and isinstance(tb, Int), "float shift")
            t = promote(ta)
            bits = t.size * 8
            m = re.fullmatch(r"\(\(u?int\d+_t\)(\d+)u?\)", b.code)
            if m and int(m.group(1)) < bits:
                count = m.group(1)
            else:
                count = f"(({b.code}) & {bits - 1})"
            return f"(({ctype(t)})(({ctype(t)})({a.code}) {op} {count}))", t
        t = common(ta, tb)
        a, b = self.floated(a, t), self.floated(b, t)
        if op in ("/", "%"):
            if isinstance(t, Int):
                # The target calls its own 64-bit routine. Its results differ from the
                # host's for some divisors above 32 bits, so lift_udiv64 repeats it.
                m = re.fullmatch(r"\(\(u?int\d+_t\)(\d+)u?(?:LL)?\)", b.code)
                if not (m and 0 < int(m.group(1)) < 1 << 32):
                    helper = f"lift_{'s' if t.signed else 'u'}{'div' if op == '/' else 'mod'}{t.size * 8}"
                    return f"{helper}(s, ({ctype(t)})({a.code}), ({ctype(t)})({b.code}))", t
            need(not (op == "%" and isinstance(t, Flt)), "float modulo")
        if op in ("&", "|", "^"):
            need(isinstance(t, Int), f"float {op}")
        return f"(({ctype(t)})(({ctype(t)})({a.code}) {op} ({ctype(t)})({b.code})))", t

    def ex_BinaryOp(self, n):
        op = n.op
        if op in ("&&", "||"):
            a = self.truth(self.ex(n.left))
            with self.branch():
                b = self.truth(self.ex(n.right))
            impure = a.impure or b.impure
            return V(f"({wrap(a.pre, a.code)} {op} {wrap(b.pre, b.code)})", S32, None, [],
                     a.calls + b.calls, impure, a.reads or b.reads, impure)
        a, b = self.rv(self.ex(n.left)), self.rv(self.ex(n.right))
        pre, calls, impure, reads = self.combine(a, b)
        late = a.late or b.late
        if op in ("<", ">", "<=", ">=", "==", "!="):
            if isinstance(a.t, Ptr) or isinstance(b.t, Ptr):
                code = f"((Word)({a.code}) {op} (Word)({b.code}))"
            else:
                need(arith(a.t) and arith(b.t), "comparison")
                t = common(a.t, b.t)
                a, b = self.floated(a, t), self.floated(b, t)
                code = f"(({ctype(t)})({a.code}) {op} ({ctype(t)})({b.code}))"
            return V(f"((int32_t){code})", S32, None, pre, calls, impure, reads, late)
        code, t = self.arith_op(op, a, b)
        return V(code, t, None, pre, calls, impure, reads, late)

    def ex_TernaryOp(self, n):
        c = self.truth(self.ex(n.cond))
        with self.branch():
            a = self.rv(self.ex(n.iftrue))
        with self.branch():
            b = self.rv(self.ex(n.iffalse))
        if isinstance(a.t, Void) or isinstance(b.t, Void):
            t = VOID
        elif isinstance(a.t, Ptr) or isinstance(b.t, Ptr):
            t = a.t if isinstance(a.t, Ptr) else b.t
        else:
            t = common(a.t, b.t)
        if not isinstance(t, Void):
            a, b = self.convert(a, t), self.convert(b, t)
        code = f"({c.code} ? {wrap(a.pre, a.code)} : {wrap(b.pre, b.code)})"
        return V(code, t, None, c.pre, c.calls + a.calls + b.calls, c.impure or a.impure or b.impure, True,
                 c.late or a.impure or b.impure)

    def ex_ExprList(self, n):
        parts, calls, impure = [], 0, False
        for e in n.exprs[:-1]:
            v = self.rv(self.ex(e))
            parts.append(wrap(v.pre, f"(void)({v.code})"))
            calls += v.calls
            impure |= v.impure
        last = self.ex(n.exprs[-1])
        if last.lv and last.lv[0] in ("mem", "var"):
            last = self.rv(last)
        return V(last.code, last.t, last.lv if last.lv and last.lv[0] == "fn" else None,
                 parts + last.pre, calls + last.calls, impure or last.impure, True)

    def member(self, base_addr, rec, name, pre, calls, impure, reads):
        need(isinstance(rec, Rec), "member of non-struct")
        path = rec.field(name)
        need(path, f"field {name}")
        off = sum(f.offset for f in path)
        f = path[-1]
        addr = f"((Word)({base_addr}) + {off}u)" if off else base_addr
        if f.bits:
            need(isinstance(f.t, Int), "bitfield type")
            return V("", f.t, ("bit", addr, f.bits[0], f.bits[1]), pre, calls, impure, reads)
        return V("", f.t, ("mem", addr), pre, calls, impure, reads)

    def ex_StructRef(self, n):
        if n.type == "->":
            v = self.rv(self.ex(n.name))
            need(isinstance(v.t, Ptr), "-> on non-pointer")
            return self.member(v.code, v.t.to, n.field.name, v.pre, v.calls, v.impure, True)
        v = self.ex(n.name)
        need(v.lv and v.lv[0] == "mem", "member of non-memory struct")
        return self.member(v.lv[1], v.t, n.field.name, v.pre, v.calls, v.impure, v.reads)

    def ex_ArrayRef(self, n):
        a, i = self.rv(self.ex(n.name)), self.rv(self.ex(n.subscript))
        if isinstance(i.t, Ptr):
            a, i = i, a
        need(isinstance(a.t, Ptr) and isinstance(i.t, Int), "subscript")
        pre, calls, impure, reads = self.combine(a, i)
        code, t = self.arith_op("+", a, i)
        return V("", t.to, ("mem", code), pre, calls, impure, True)

    def read(self, ref, t):
        """A local that may be unassigned here says so instead of reading an
        undefined host value."""
        if ref not in self.known:
            return ref
        name = ref[2:].rpartition("_")[0]
        name = self.copies.get(name, name)
        if name in self.watched:
            return f"({self.known[ref]} ? {ref} : ({ctype(t)})lift_used(s, @@IN{self.name}.{name}@@, (Word){ref}))"
        text = f'"{self.name}.{ref[2:].rpartition("_")[0]}"'
        return f"({self.known[ref]} ? {ref} : ({ctype(t)})lift_leftover(s, {text}))"

    def store(self, lv, t, value, node=None):
        """Return code that stores an already converted value and yields it."""
        if lv[0] == "var" and node is not None:
            number = self.variables.index(lv[1])
            code = self.point(node, "x", t, self.store(lv, t, value))
            return code.replace(":", f"={number}:", 1) if code[0] == "\x01" else code
        if lv[0] == "var":
            # The value may itself read the variable, so the flag comes after.
            known = f"{self.known[lv[1]]} = 1, " if lv[1] in self.known else ""
            if lv[1] in self.mirrored:
                return f"(@@M{self.mirrored[lv[1]]}@@({lv[1]} = {value}), {known}{lv[1]})"
            return f"({lv[1]} = {value}, {known}{lv[1]})" if known else f"({lv[1]} = {value})"
        if lv[0] == "mem":
            self.stores = True
            return f"{STORE[key(t)]}(s, {lv[1]}, {value})"
        if lv[0] == "bit":
            self.stores = True
            _, addr, shift, width = lv
            ut = Int(t.size, False)
            mask = ((1 << width) - 1) << shift
            tmp, val = self.temp(U32), self.temp(t)
            unit = LOAD[key(ut)].format(tmp)
            # The result is the value as read back from the field.
            back = self.rv(V("", t, ("bit", tmp, shift, width))).code
            return (f"({val} = {value}, {tmp} = {addr}, {STORE[key(ut)]}(s, {tmp}, ({ctype(ut)})(((uint32_t){unit} & "
                    f"~{hex(mask)}u) | (((uint32_t){val} << {shift}) & {hex(mask)}u))), {back})")
        raise Unsupported("store target")

    def hoist(self, lv, pre):
        """Evaluate a memory address once for read-modify-write."""
        if lv[0] == "mem":
            tmp = self.temp(U32)
            return ("mem", tmp), pre + [f"{tmp} = {lv[1]}"]
        if lv[0] == "bit":
            tmp = self.temp(U32)
            return ("bit", tmp, lv[2], lv[3]), pre + [f"{tmp} = {lv[1]}"]
        return lv, pre

    def incdec(self, target, op, post):
        v = self.ex(target)
        need(v.lv and v.lv[0] in ("var", "mem", "bit"), "increment target")
        need(scalar(v.t), "increment of aggregate")
        lv, pre = self.hoist(v.lv, v.pre)
        cur = V(self.read(lv[1], v.t) if lv[0] == "var" else "", v.t, lv)
        cur.node = target
        cur = self.rv(cur)
        one = V("((int32_t)1)", S32)
        sign = "+" if op == "++" else "-"
        if post:
            old = self.temp(cur.t)
            code, t = self.arith_op(sign, V(old, cur.t), one)
            code = self.point(target, "w", t, code)
            new = self.convert(V(code, t), v.t).code
            pre = pre + [f"{old} = {cur.code}", self.store(lv, v.t, new, target)]
            return V(old, cur.t, None, pre, v.calls, True, True)
        code, t = self.arith_op(sign, cur, one)
        code = self.point(target, "w", t, code)
        new = self.convert(V(code, t), v.t).code
        return V(self.store(lv, v.t, new, target), v.t, None, pre, v.calls, True, True, True)

    def ex_Assignment(self, n):
        lhs_t = self.ex(n.lvalue)
        if isinstance(lhs_t.t, Rec):
            # Structure copy: byte for byte, the value is not used.
            rhs = self.ex(n.rvalue)
            need(n.op == "=" and isinstance(rhs.t, Rec) and size(rhs.t) == size(lhs_t.t), "struct assignment")
            need(lhs_t.lv and lhs_t.lv[0] == "mem" and rhs.lv and rhs.lv[0] == "mem", "struct assignment")
            pre, calls, impure, reads = self.combine(lhs_t, rhs)
            self.stores = True
            return V(f"lift_copy(s, {lhs_t.lv[1]}, {rhs.lv[1]}, {size(lhs_t.t)}u)", VOID, None, pre, calls,
                     True, True)
        if n.op == "=" and isinstance(n.lvalue, c_ast.ID) and isinstance(n.rvalue, c_ast.ID) and \
                self.copies.get(n.lvalue.name) == n.rvalue.name:
            # Copying a leftover is not a use yet. The copy stays marked.
            to, of = self.find(n.lvalue.name), self.find(n.rvalue.name)
            need(ctype(to[2]) == ctype(of[2]), "copy of a leftover")
            return V(f"({self.known[to[1]]} = {self.known[of[1]]}, {to[1]} = {of[1]})", to[2], None, [], 0, True, True, True)
        rhs = self.rv(self.ex(n.rvalue))
        lhs = self.ex(n.lvalue)
        need(lhs.lv and lhs.lv[0] in ("var", "mem", "bit"), "assignment target")
        need(not (lhs.calls and rhs.calls), "calls on both sides of assignment")
        pre = list(rhs.pre)
        if n.op == "=":
            value = self.convert(rhs, lhs.t)
            if rhs.calls:
                tmp = self.temp(lhs.t if not isinstance(lhs.t, Int) else lhs.t)
                pre.append(f"{tmp} = {value.code}")
                value = V(tmp, lhs.t)
            pre += lhs.pre
            code = self.store(lhs.lv, lhs.t, value.code, n)
            return V(code, lhs.t, None, pre, lhs.calls + rhs.calls, True, True, True)
        lv, lpre = self.hoist(lhs.lv, lhs.pre)
        if rhs.calls:
            tmp = self.temp(rhs.t)
            pre.append(f"{tmp} = {rhs.code}")
            rhs = V(tmp, rhs.t)
        pre += lpre
        cur = V(self.read(lv[1], lhs.t) if lv[0] == "var" else "", lhs.t, lv)
        cur.node = n.lvalue
        code, t = self.arith_op(n.op[:-1], self.rv(cur), rhs)
        code = self.point(n, "w", t, code)
        value = self.convert(V(code, t), lhs.t)
        return V(self.store(lv, lhs.t, value.code, n), lhs.t, None, pre, lhs.calls + rhs.calls, True, True, True)

    def ex_FuncCall(self, n):
        if isinstance(n.name, c_ast.ID) and n.name.name == "__lift_asm":
            for name in self.p.leftovers[self.unit][int(n.args.exprs[0].value)]:
                local = self.find(name)
                need(local and (local[0] == "mem" and name in self.places or name in self.bound),
                     f"leftover {name} has no place")
            pre = []
            for e in n.args.exprs[1:]:
                v = self.ex(e)
                pre += v.pre + [v.code]
            return V("((void)0)", VOID, None, pre, 0, bool(pre), True)
        if isinstance(n.name, c_ast.ID) and n.name.name == "__lift_bind":
            name, reg = n.args.exprs[0].name, int(n.args.exprs[1].value)
            if name not in self.kept:
                return V("((void)0)", VOID)
            # The compiler gave the variable this register, so before its
            # first assignment it reads what the register held on entry.
            need(reg and reg not in (28, 29, 31), "leftover system register")
            local = self.find(name)
            need(local and local[0] == "var", f"leftover {name}")
            self.bound.add(name)
            code = f"{local[1]} = ({ctype(local[2])}){self.incoming(name, reg)}"
            return V("((void)0)", VOID, None, [code], 0, True, True)
        if isinstance(n.name, c_ast.ID) and n.name.name == "__lift_goto":
            labels = self.labels.get(n.args.exprs[0].name)
            need(labels, "computed goto")
            v = self.rv(self.ex(n.args.exprs[1]))
            need(isinstance(v.t, Int), "computed goto")
            cases = " ".join(f"case {k}: goto L_{label};" for k, label in enumerate(labels))
            v.pre.append(("goto", v.code, cases))
            return V("((void)0)", VOID, None, v.pre, v.calls, True, True)
        if isinstance(n.name, c_ast.ID) and n.name.name in ("__builtin_memcpy", "abs", "__builtin_abs", "__builtin_sqrtf") \
                and not self.find(n.name.name) and n.name.name not in self.env.defs:
            return self.intrinsic(n.name.name, [self.rv(self.ex(a)) for a in n.args.exprs])
        if isinstance(n.name, c_ast.ID) and not self.find(n.name.name) and n.name.name not in self.env.functions \
                and n.name.name not in self.env.globals:
            self.env.functions[n.name.name] = Fn(S32, None, False)  # C89 implicit declaration
        callee = self.ex(n.name)
        if not (callee.lv and callee.lv[0] in ("fn", "fnptr")):
            callee = self.rv(callee)
        if isinstance(callee.t, Ptr) and isinstance(callee.t.to, Fn):
            callee = V(callee.code, callee.t.to, ("fnptr", callee.code), callee.pre, callee.calls,
                       callee.impure, callee.reads)
        need(isinstance(callee.t, Fn), "call of non-function")
        ft = callee.t
        args = [self.rv(self.ex(a)) for a in (n.args.exprs if n.args else [])]
        if ft.varargs:
            fixed = len(ft.params)
            need(len(args) >= fixed, "argument count")
            extra = [promote(decay(a.t)) for a in args[fixed:]]
            need(all(isinstance(t, (Int, Ptr)) and size(t) == 4 for t in extra), "variadic call")
            ft = Fn(ft.ret, ft.params + extra, False)
        if ft.params is None:
            need(all(isinstance(a.t, (Int, Ptr)) and size(a.t) == 4 or isinstance(a.t, Int) and a.t.size < 4
                     for a in args), "unprototyped call")
            params = [promote(a.t) for a in args]
        else:
            params = ft.params
            need(len(params) == len(args), "argument count")
        for p in params:
            need(scalar(p), "aggregate argument")
        need(isinstance(ft.ret, Void) or scalar(ft.ret), "aggregate return")
        conv = [self.convert(a, p) for a, p in zip(args, params)]
        self.sequence(conv)
        pre = list(callee.pre)
        codes, whole = [], {}
        for k, a in enumerate(conv):
            pre += a.pre
            if isinstance(params[k], Int) and params[k].size < 4 and isinstance(args[k].t, Int):
                # The register still holds the wider value. The callee can save all of it.
                whole[k] = self.temp(U32)
                pre.append(f"{whole[k]} = (Word)({args[k].code})")
                codes.append(self.temp(a.t))
                pre.append(f"{codes[k]} = ({ctype(a.t)}){whole[k]}")
                continue
            if a.calls and len(conv) > 1:
                tmp = self.temp(a.t)
                pre.append(f"{tmp} = {a.code}")
                codes.append(tmp)
            else:
                codes.append(a.code)
        target_code = callee.code
        # The arguments are complete before the call begins, in the order in
        # which the call expression itself would evaluate them.
        for k, a in enumerate(conv):
            if codes[k] == a.code and not re.fullmatch(r"t\d+|\(\(\w+\)-?\d+u?\)", a.code):
                codes[k] = self.temp(a.t)
                pre.append(f"{codes[k]} = {a.code}")
        if not (callee.lv and callee.lv[0] == "fn"):
            target_code = self.temp(U32)
            pre.append(f"{target_code} = {callee.code}")
        pre.append(self.point(n, "b", VOID))
        if callee.lv and callee.lv[0] == "fn":
            target = callee.lv[1]
            self.callees.add(target)
            call = self.p.direct_call(self, target, ft, params, codes, n, whole)
        else:
            self.indirect = True
            self.guest_calls = True
            call = self.p.guest_call(self, target_code, ft.ret, params, codes, n)
        call = self.point(n, "c", ft.ret, call)
        if callee.lv and callee.lv[0] == "fn" and callee.lv[1] == "sqrtf" and self.env.compiler == "gcc":
            # GCC takes the root itself and calls only for a result that is not a number.
            tmp, ready = self.temp(ft.ret), pre.pop()
            pre.append(f"{tmp} = sqrtf({codes[0]})")
            pre.append(f"(void)({tmp} != {tmp} ? ({ready}, {tmp} = {call}) : {tmp})")
            return V(tmp, ft.ret, None, pre, 1, True, True)
        if isinstance(ft.ret, Void):
            pre.append(call)
            return V("((void)0)", VOID, None, pre, 1, True, True)
        tmp = self.temp(ft.ret)
        pre.append(f"{tmp} = {call}")
        return V(tmp, ft.ret, None, pre, 1, True, True)

    def intrinsic(self, name, args):
        """GCC expands these inline; nothing is called in the original."""
        if name == "__builtin_memcpy":
            need(len(args) == 3 and isinstance(args[0].t, Ptr) and isinstance(args[1].t, Ptr), "memcpy")
            a = [self.convert(x, t) for x, t in zip(args, (args[0].t, args[1].t, U32))]
            need(sum(1 for x in a if x.calls) == 0, "memcpy arguments with calls")
            self.stores = True
            return V(f"lift_copy(s, {a[0].code}, {a[1].code}, {a[2].code})", Ptr(VOID), None, merge(*a),
                     0, True, True)
        if name == "__builtin_sqrtf":
            need(len(args) == 1 and isinstance(args[0].t, Flt), "sqrtf")
            v = self.convert(args[0], F32)
            return V(f"sqrtf({v.code})", F32, None, v.pre, v.calls, v.impure, v.reads)
        need(len(args) == 1 and isinstance(args[0].t, Int), "abs")
        v = self.convert(args[0], S32)
        tmp = self.temp(S32)
        return V(f"(({tmp} = {v.code}) < 0 ? (int32_t)(0u - (uint32_t){tmp}) : {tmp})", S32, None, v.pre,
                 v.calls, v.impure, v.reads)

    # Statements -------------------------------------------------------
    def stmt(self, n, out, depth):
        ind = "    " * depth
        if n is None:
            return
        if not isinstance(n, (c_ast.Compound, c_ast.Decl, c_ast.DeclList, c_ast.Typedef, c_ast.Case, c_ast.Default,
                              c_ast.Label)):
            out.append(ind + self.point(n, "s", VOID) + ";")
        if isinstance(n, c_ast.Compound):
            out.append(ind + "{")
            self.scopes.append({})
            outer = self.region
            for item in n.block_items or []:
                self.stmt(item, out, depth + 1)
            self.region = outer
            self.scopes.pop()
            out.append(ind + "}")
        elif isinstance(n, c_ast.Decl):
            if "static" in n.storage and isinstance(n.init, c_ast.InitList) and all(
                    isinstance(e, c_ast.ID) and e.name.startswith("__lift_label_") for e in n.init.exprs):
                self.labels[n.name] = [e.name[len("__lift_label_"):] for e in n.init.exprs]
                return
            t = self.env.resolve(n.type)
            if "static" in n.storage:
                # The build places these in the original's .bss, in order.
                fields = self.p.statics.get(self.name, [])
                need(self.statics < len(fields) and n.init is None and scalar(t), "static local")
                address, width = fields[self.statics]
                need(width == size(t), "static local")
                self.statics += 1
                self.scopes[-1][n.name] = ("mem", f"0x{address:08x}u", t)
                return
            if "extern" in n.storage or isinstance(t, Fn):
                need(n.init is None, "initialized extern")
                if isinstance(t, Fn):
                    self.env.functions.setdefault(n.name, t)
                else:
                    self.scopes[-1][n.name] = ("global", n.name, t)
                return
            need(not isinstance(t, Fn), "local function declaration")
            if isinstance(t, Arr) and t.n is None and isinstance(n.init, c_ast.InitList):
                t = Arr(t.of, len(n.init.exprs))
            entry = self.declare(n.name, t)
            if n.name in self.inherit:
                need(entry[0] == "var" and n.init is None, f"leftover {n.name}")
                self.bound.add(n.name)
                out.append(ind + f"{entry[1]} = ({ctype(t)}){self.incoming(n.name, self.inherit[n.name])};")
            if n.init is not None:
                self.initialize(entry, t, n.init, out, ind)
        elif isinstance(n, c_ast.DeclList):
            for d in n.decls:
                self.stmt(d, out, depth)
        elif isinstance(n, c_ast.Typedef):
            self.env.typedefs[n.name] = self.env.resolve(n.type)
        elif isinstance(n, c_ast.Return):
            if n.expr is None:
                need(isinstance(self.ft.ret, Void), "return without value")
                out.append(ind + "return;")
            else:
                v = self.convert(self.rv(self.ex(n.expr)), self.ft.ret)
                out.append(ind + f"return {wrap(v.pre, v.code)};")
        elif isinstance(n, c_ast.If):
            c = self.truth(self.ex(n.cond))
            out.append(ind + f"if ({wrap(c.pre, c.code)})")
            self.block(n.iftrue, out, depth)
            if n.iffalse is not None:
                out.append(ind + "else")
                self.block(n.iffalse, out, depth)
        elif isinstance(n, c_ast.While):
            c = self.truth(self.ex(n.cond))
            out.append(ind + f"while ({wrap(c.pre, c.code)})")
            at = len(out)
            self.block(n.stmt, out, depth)
            if not c.impure and (isinstance(n.stmt, c_ast.EmptyStatement)
                                 or isinstance(n.stmt, c_ast.Compound) and not n.stmt.block_items):
                # Only something outside the game can end this wait.
                out.insert(at + 1, ind + f"    lift_pause(s, {self.pauses.get('wait', '0')}u);")
        elif isinstance(n, c_ast.DoWhile):
            out.append(ind + "do")
            self.block(n.stmt, out, depth)
            c = self.truth(self.ex(n.cond))
            out.append(ind + f"while ({wrap(c.pre, c.code)});")
        elif isinstance(n, c_ast.For):
            out.append(ind + "{")
            self.scopes.append({})
            if isinstance(n.init, (c_ast.DeclList, c_ast.Decl)):
                self.stmt(n.init, out, depth + 1)
                init = ""
            elif n.init is not None:
                v = self.rv(self.ex(n.init))
                init = wrap(v.pre, f"(void)({v.code})")
            else:
                init = ""
            cond = ""
            if n.cond is not None:
                c = self.truth(self.ex(n.cond))
                cond = wrap(c.pre, c.code)
            step = ""
            if n.next is not None:
                with self.branch():
                    v = self.rv(self.ex(n.next))
                step = wrap(v.pre, f"(void)({v.code})")
            out.append(ind + f"    for ({init}; {cond}; {step})")
            at = len(out)
            turn = self.pauses.pop("loop", None) if n.cond is None else None
            self.block(n.stmt, out, depth + 1)
            if isinstance(n.stmt, c_ast.EmptyStatement) or isinstance(n.stmt, c_ast.Compound) and not n.stmt.block_items:
                out.insert(at + 1, ind + f"        {self.point(n.stmt, 's', VOID)};")
            if turn:
                out.insert(at + 1, ind + f"        lift_pause(s, {turn}u);")
            self.scopes.pop()
            out.append(ind + "}")
        elif isinstance(n, c_ast.Switch):
            v = self.rv(self.ex(n.cond))
            need(isinstance(v.t, Int), "switch on non-integer")
            t = promote(v.t)
            out.append(ind + f"switch (({ctype(t)})({wrap(v.pre, v.code)}))")
            self.block(n.stmt, out, depth)
        elif isinstance(n, c_ast.Case):
            out.append(ind + f"case {self.env.const(n.expr)}:")
            with self.branch():
                for s in n.stmts or []:
                    self.stmt(s, out, depth + 1)
        elif isinstance(n, c_ast.Default):
            out.append(ind + "default:")
            with self.branch():
                for s in n.stmts or []:
                    self.stmt(s, out, depth + 1)
        elif isinstance(n, c_ast.Break):
            out.append(ind + "break;")
        elif isinstance(n, c_ast.Continue):
            out.append(ind + "continue;")
        elif isinstance(n, c_ast.Goto):
            out.append(ind + f"goto L_{n.name};")
        elif isinstance(n, c_ast.Label):
            out.append(ind + f"L_{n.name}:;")
            self.branches += 1  # a jump gets here past what stands above
            self.region = [*self.region[:-1], self.branches]
            self.stmt(n.stmt, out, depth)
        elif isinstance(n, c_ast.EmptyStatement):
            out.append(ind + ";")
        else:
            v = self.ex(n)
            if v.lv and v.lv[0] in ("mem", "bit"):
                v = self.rv(v)
            if v.pre and isinstance(v.pre[-1], tuple):
                _, value, cases = v.pre.pop()
                out.append(ind + f"switch ({wrap(v.pre, value)}) {{ {cases} }}")
                out.append(ind + "lift_wild_jump(s);")
                return
            code = v.code if v.code else "(void)0"
            out.append(ind + wrap(v.pre, f"(void)({code})") + ";")

    def block(self, n, out, depth):
        with self.branch():
            if isinstance(n, c_ast.Compound):
                self.stmt(n, out, depth)
            else:
                out.append("    " * depth + "{")
                self.scopes.append({})
                self.stmt(n, out, depth + 1)
                self.scopes.pop()
                out.append("    " * depth + "}")

    def initialize(self, entry, t, init, out, ind):
        kind, ref, _ = entry
        if kind == "var":
            v = self.convert(self.rv(self.ex(init)), t)
            out.append(ind + f"{self.store(('var', ref), t, wrap(v.pre, v.code), init)};")
            return
        base = ref
        if not isinstance(init, c_ast.InitList) and isinstance(t, Rec):
            v = self.ex(init)
            need(isinstance(v.t, Rec) and size(v.t) == size(t) and v.lv and v.lv[0] == "mem",
                 "aggregate initializer from expression")
            self.stores = True
            out.append(ind + wrap(v.pre, f"(void)lift_copy(s, {base}, {v.lv[1]}, {size(t)}u)") + ";")
            return
        if not isinstance(init, c_ast.InitList):
            need(scalar(t), "aggregate initializer from expression")
            v = self.convert(self.rv(self.ex(init)), t)
            self.stores = True
            out.append(ind + wrap(v.pre, f"(void){STORE[key(t)]}(s, {base}, {v.code})") + ";")
            return
        self.stores = True
        out.append(ind + f"lift_zero(s, {base}, {size(t)}u);")
        self.init_list(base, t, init, out, ind)

    def init_list(self, addr, t, init, out, ind):
        if isinstance(t, Arr):
            need(isinstance(init, c_ast.InitList), "array initializer")
            for i, e in enumerate(init.exprs):
                need(not isinstance(e, c_ast.NamedInitializer), "designated initializer")
                self.init_list(f"({addr} + {i * size(t.of)}u)", t.of, e, out, ind)
        elif isinstance(t, Rec):
            need(isinstance(init, c_ast.InitList) and not t.union, "struct initializer")
            fields = [f for f in t.fields if f.name is not None]
            for f, e in zip(fields, init.exprs):
                need(not f.bits and not isinstance(e, c_ast.NamedInitializer), "bitfield initializer")
                self.init_list(f"({addr} + {f.offset}u)", f.t, e, out, ind)
        else:
            if isinstance(init, c_ast.InitList):
                need(len(init.exprs) == 1, "scalar braces")
                init = init.exprs[0]
            v = self.convert(self.rv(self.ex(init)), t)
            out.append(ind + wrap(v.pre, f"(void){STORE[key(t)]}(s, {addr}, {v.code})") + ";")

    def incoming(self, name, reg):
        self.reads.append((name, reg, 4))
        return f"lift_incoming(s, @@IN{self.name}.{name}@@)"

    def registers(self, body):
        """Kept outputs that a register binding will supply."""
        out = set()

        class Visitor(c_ast.NodeVisitor):
            def visit_FuncCall(self, n):
                if isinstance(n.name, c_ast.ID) and n.name.name == "__lift_bind":
                    out.add(n.args.exprs[0].name)
        Visitor().visit(body)
        return out & self.kept

    def lower(self):
        ft = self.ft
        need(not ft.varargs and ft.params is not None, "variadic or unprototyped definition")
        need(isinstance(ft.ret, Void) or scalar(ft.ret), "aggregate return")
        slot_count(ft.params)
        self.mark_taken(self.node.body)
        self.scopes.append({})
        params, prologue = [], []
        decl_params = self.node.decl.type.args.params if self.node.decl.type.args else []
        for p, t in zip([d for d in decl_params if not isinstance(self.env.resolve(d.type), Void)], ft.params):
            need(scalar(t), "aggregate parameter")
            pname = f"a_{p.name}"
            params.append((pname, t))
            if p.name in self.taken:
                entry = self.declare(p.name, t, mem=True)
                prologue.append(f"    (void){STORE[key(t)]}(s, {entry[1]}, {pname});")
            else:
                self.variables.append(pname)
                self.scopes[-1][p.name] = ("var", pname, t)
                if p.name in self.publish:
                    self.mirrored[pname] = self.publish[p.name]
                    prologue.append(f"    @@M{self.publish[p.name]}@@{pname};")
        prologue += [f"    @@M{r}@@{v:#x}u;" for r, v in self.constants.items()]
        noted = set(self.places) | set(self.inherit) | self.registers(self.node.body)
        reads = Flow(self.node, self.taken).reads
        self.uncertain = [v for v in reads if v not in noted]
        # Leftover registers that some path really uses get a counter there.
        self.watched = [v for v in reads if v in self.inherit or v in self.registers(self.node.body)]
        self.copies = Copies(self.node.body, self.watched, self.taken).found
        body = []
        self.stmt(self.node.body, body, 1)
        self.params = params
        return prologue, body


# ---------------------------------------------------------------- leftover reads

class Copies(c_ast.NodeVisitor):
    """Locals that some statement sets to nothing but a leftover register."""

    def __init__(self, node, watched, taken):
        self.watched, self.taken, self.found, self.locals = watched, taken, {}, []
        self.visit(node)
        self.found = {k: v for k, v in self.found.items() if self.locals.count(k) == 1}

    def visit_Decl(self, n):
        self.locals.append(n.name)
        self.generic_visit(n)

    def visit_Assignment(self, n):
        if n.op == "=" and isinstance(n.lvalue, c_ast.ID) and isinstance(n.rvalue, c_ast.ID) and \
                n.rvalue.name in self.watched and n.lvalue.name not in (*self.taken, *self.watched):
            self.found[n.lvalue.name] = n.rvalue.name
        self.generic_visit(n)


class Flow(c_ast.NodeVisitor):
    """Scalar locals that some path reads before assigning. The original then
    uses whatever the register or stack slot held, and host C has no defined
    value at all, so each one needs an entry in leftovers.tsv.

    A small control-flow graph of reads and writes. Every branch counts as
    possible, which can only report too much."""

    def __init__(self, node, taken):
        self.taken, self.blocks, self.scopes = taken, [], [{}]
        self.labels, self.loops, self.count = {}, [], 0
        self.names = {}
        self.at = self.block()
        for p in node.decl.type.args.params if node.decl.type.args else []:
            if getattr(p, "name", None):
                self.scopes[0][p.name] = None
        self.visit(node.body)
        self.reads = self.solve()

    def block(self, *before):
        b = dict(events=[], after=[])
        self.blocks.append(b)
        for prior in before:
            prior["after"].append(b)
        return b

    def jump(self, to):
        self.at["after"].append(to)
        self.at = self.block()

    def label(self, name):
        if name not in self.labels:
            self.labels[name] = self.block()
        return self.labels[name]

    def lookup(self, name):
        for sc in reversed(self.scopes):
            if name in sc:
                return sc[name]
        return None

    def event(self, kind, name):
        v = self.lookup(name)
        if v is not None:
            self.at["events"].append((kind, v))

    def solve(self):
        """Forward: variables certainly assigned on entry to each block."""
        full = set(self.names)
        state = {id(b): None for b in self.blocks}
        state[id(self.blocks[0])] = set()
        work = [self.blocks[0]]
        found = {}
        while work:
            b = work.pop()
            have = set(state[id(b)])
            for kind, v in b["events"]:
                if kind == "write":
                    have.add(v)
            for n in b["after"]:
                old = state[id(n)]
                new = have if old is None else old & have
                if old is None or new != old:
                    state[id(n)] = set(new)
                    work.append(n)
        for b in self.blocks:
            if state[id(b)] is None:
                continue
            have = set(state[id(b)])
            for kind, v in b["events"]:
                if kind == "write":
                    have.add(v)
                elif v not in have and v in full:
                    found[self.names[v]] = True
        return sorted(found)

    # Declarations and expressions, in evaluation order
    def visit_Compound(self, n):
        self.scopes.append({})
        for item in n.block_items or []:
            self.visit(item)
        self.scopes.pop()

    def visit_Decl(self, n):
        if n.init is not None:
            self.visit(n.init)
        kind = n.type
        plain = isinstance(kind, c_ast.TypeDecl) and not isinstance(kind.type, (c_ast.Struct, c_ast.Union)) or \
            isinstance(kind, c_ast.PtrDecl)
        if not plain or "extern" in n.storage or "static" in n.storage or n.name in self.taken:
            self.scopes[-1][n.name] = None
            return
        self.count += 1
        v = (n.name, self.count)
        self.names[v] = n.name
        self.scopes[-1][n.name] = v
        # A declaration reached again, as in a loop body, starts over.
        self.at["events"].append(("read", None))
        if n.init is not None:
            self.at["events"].append(("write", v))

    def visit_ID(self, n):
        self.event("read", n.name)

    def visit_StructRef(self, n):
        self.visit(n.name)

    def visit_NamedInitializer(self, n):
        self.visit(n.expr)

    def visit_Assignment(self, n):
        self.visit(n.rvalue)
        if isinstance(n.lvalue, c_ast.ID):
            if n.op != "=":
                self.event("read", n.lvalue.name)
            self.event("write", n.lvalue.name)
        else:
            self.visit(n.lvalue)

    def visit_UnaryOp(self, n):
        if n.op == "sizeof":
            return
        self.visit(n.expr)
        if n.op in ("++", "--", "p++", "p--") and isinstance(n.expr, c_ast.ID):
            self.event("write", n.expr.name)

    def visit_FuncCall(self, n):
        name = n.name.name if isinstance(n.name, c_ast.ID) else None
        if name == "__lift_bind":
            return
        if name == "__lift_asm":
            for e in n.args.exprs[1:]:
                self.visit(e)
            return
        if name == "__lift_goto":
            self.visit(n.args.exprs[1])
            for label in self.tables.get(n.args.exprs[0].name, ()) if hasattr(self, "tables") else ():
                self.at["after"].append(self.label(label))
            self.at = self.block()
            return
        if name is None or self.lookup(name) is not None:
            self.visit(n.name)
        if n.args:
            self.visit(n.args)

    def visit_BinaryOp(self, n):
        self.visit(n.left)
        if n.op in ("&&", "||"):
            start = self.at
            self.at = self.block(start)
            self.visit(n.right)
            self.at = self.block(start, self.at)
        else:
            self.visit(n.right)

    def visit_TernaryOp(self, n):
        self.visit(n.cond)
        start = self.at
        self.at = self.block(start)
        self.visit(n.iftrue)
        one = self.at
        self.at = self.block(start)
        self.visit(n.iffalse)
        self.at = self.block(one, self.at)

    # Statements
    @staticmethod
    def forever(cond):
        return cond is None or isinstance(cond, c_ast.Constant) and cond.value not in ("0",)

    @staticmethod
    def never(cond):
        return isinstance(cond, c_ast.Constant) and cond.value == "0"

    def visit_If(self, n):
        self.visit(n.cond)
        start = self.at
        self.at = self.block(start)
        self.visit(n.iftrue)
        one = self.at
        self.at = self.block(start)
        if n.iffalse is not None:
            self.visit(n.iffalse)
        self.at = self.block(one, self.at)

    def loop(self, head, body, step, out):
        self.loops.append((step, out))
        self.visit(body)
        self.loops.pop()

    def visit_While(self, n):
        head = self.block(self.at)
        out = self.block()
        self.at = head
        if not self.forever(n.cond):
            self.visit(n.cond)
            self.at["after"].append(out)
        self.at = self.block(self.at)
        self.loop(head, n.stmt, head, out)
        self.at["after"].append(head)
        self.at = out

    def visit_DoWhile(self, n):
        head = self.block(self.at)
        step, out = self.block(), self.block()
        self.at = head
        self.loop(head, n.stmt, step, out)
        self.at["after"].append(step)
        self.at = step
        if not self.forever(n.cond):
            self.visit(n.cond)
            self.at["after"].append(out)
        if not self.never(n.cond):
            self.at["after"].append(head)
        self.at = out

    def visit_For(self, n):
        self.scopes.append({})
        if n.init is not None:
            self.visit(n.init)
        head = self.block(self.at)
        step, out = self.block(), self.block()
        self.at = head
        if not self.forever(n.cond):
            self.visit(n.cond)
            self.at["after"].append(out)
        self.at = self.block(self.at)
        self.loop(head, n.stmt, step, out)
        self.at["after"].append(step)
        self.at = step
        if n.next is not None:
            self.visit(n.next)
        self.at["after"].append(head)
        self.at = out
        self.scopes.pop()

    def visit_Switch(self, n):
        self.visit(n.cond)
        head, out = self.at, self.block()
        outer = getattr(self, "switch", None)
        self.switch = dict(head=head, default=False)
        self.loops.append((self.loops[-1][0] if self.loops else None, out))
        self.at = self.block()
        self.visit(n.stmt)
        self.loops.pop()
        self.at["after"].append(out)
        if not self.switch["default"]:
            head["after"].append(out)
        self.switch = outer
        self.at = out

    def visit_Case(self, n):
        self.at = self.block(self.at, self.switch["head"])
        for s in n.stmts or []:
            self.visit(s)

    def visit_Default(self, n):
        self.switch["default"] = True
        self.at = self.block(self.at, self.switch["head"])
        for s in n.stmts or []:
            self.visit(s)

    def visit_Break(self, n):
        self.jump(self.loops[-1][1])

    def visit_Continue(self, n):
        self.jump(self.loops[-1][0])

    def visit_Return(self, n):
        if n.expr is not None:
            self.visit(n.expr)
        self.at = self.block()

    def visit_Goto(self, n):
        self.jump(self.label(n.name))

    def visit_Label(self, n):
        here = self.label(n.name)
        self.at["after"].append(here)
        self.at = here
        self.visit(n.stmt)


# ---------------------------------------------------------------- program

class Program:
    def __init__(self, root, rules, cpp=("gcc",), cache=None, trace=False):
        self.root, self.cpp, self.cache = root, list(cpp), cache
        # The number that Machine.bank has while a scope's code is loaded, and
        # the assembly that switches threads.
        self.bank, bounds = {"global": 0}, {}
        for r in csv.DictReader((rules / "game.tsv").open(encoding="utf-8"), delimiter="\t"):
            (self.bank if r["kind"] == "bank" else bounds)[r["name"]] = int(r["value"], 0)
        self.switches = bounds["start"], bounds["end"]
        self.rows = list(csv.DictReader((root / "config/functions.tsv").open(encoding="utf-8"), delimiter="\t"))
        # C equivalents of hand-written assembly, bound and compared alike.
        self.assembly = []
        table = rules / "assembly.tsv"
        for r in csv.DictReader(table.open(encoding="utf-8"), delimiter="\t") if table.exists() else ():
            self.assembly.append({**r, "status": "match", "unit": "assembly_" + r["unit"]})
        self.rows += self.assembly
        self.by_name = {}
        for r in self.rows:
            self.by_name.setdefault((r["scope"], r["name"]), r)
        self.holds = self.read_holds(root / "config/lift_holds.tsv")
        # A trace lifts these too. That is how their fault is found.
        self.doubts = {} if trace else self.read_doubts(rules / "held.tsv")
        self.symbols = {}
        for ld in [root / "config/symbols.ld", *sorted((root / "config").glob("overlay_*.ld"))]:
            for name, value in re.findall(r"^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", ld.read_text(), re.M):
                self.symbols.setdefault((ld.stem, name), int(value, 16))
        self.units = {p.stem: p for p in (root / "src").rglob("*.c")}
        self.units.update({f"assembly_{p.stem}": p for p in (rules / "assembly").glob("*.c")})
        self.leftovers = {}
        self.notes, self.shared, self.constants = {}, set(), {}
        self.unreturned = {}  # what the original returns when no return statement ran
        table = rules / "leftovers.tsv"
        for r in csv.DictReader(table.open(encoding="utf-8"), delimiter="\t") if table.exists() else ():
            if r["variable"] == "-":
                self.constants.setdefault((r["scope"], r["function"]), {})[int(r["place"][2:])] = int(r["value"], 0)
                continue
            if r["variable"] == "return":
                self.unreturned[r["scope"], r["function"]] = r["place"] if r["place"] == "dead" else int(r["value"], 0)
                continue
            if r["place"] != "asm":
                self.notes.setdefault((r["scope"], r["function"]), {})[r["variable"]] = r["place"]
            if r["value"] == "thread":
                self.shared.add((r["scope"], r["function"], r["variable"]))
        # Where a function hands the step back to the host.
        self.pauses = {}
        table = rules / "pauses.tsv"
        for r in csv.DictReader(table.open(encoding="utf-8"), delimiter="\t") if table.exists() else ():
            self.pauses.setdefault((r["scope"], r["function"]), []).append((r["kind"], f"0x{r['address']}"))
        self.statics = {}   # addresses and sizes of a function's static locals
        table = root / "config/ido_bss.tsv"
        for r in csv.DictReader(table.open(encoding="utf-8"), delimiter="\t") if table.exists() else ():
            self.statics[r["name"]] = [(int(r["start"], 16) + int(at, 16), int(n)) for at, n in
                                       re.findall(r"\b([0-9A-F]+):(\d)\b", r["layout"])]
        self.envs = {}
        self.lifted = {}    # (scope, name) -> info
        self.rejected = {}
        self.order = []
        self.pending = []
        self.trace = trace  # emit every point instead of the layouts
        self.layouts, self.stale, self.twice = {}, [], []
        table = rules / "layouts.tsv"
        if trace != "plain" and table.exists():
            for r in csv.DictReader(table.open(encoding="utf-8"), delimiter="\t"):
                self.layouts[r["scope"], r["start"]] = Layout(r)

    def env(self, unit, compiler):
        if unit in self.envs:
            return self.envs[unit]
        path = self.units[unit]
        self.leftovers[unit] = []
        text = asm_markers(path.read_text(encoding="utf-8"), self.leftovers[unit])
        pp = subprocess.run([*self.cpp, "-E", "-P", "-x", "c", "-nostdinc", "-undef", "-I", str(path.parent), "-I",
                             str(self.root / "src/n64/include"), "-D__attribute__(x)=", "-D__extension__=",
                             "-D__inline__=inline", "-D__volatile__=volatile", "-D__const__=const", "-"],
                            input=text, capture_output=True, text=True)
        if pp.returncode:
            raise Unsupported("preprocessor: " + pp.stderr.strip().splitlines()[0])
        ast = self.parse(pp.stdout, unit)
        env = Env(ast, compiler)
        self.envs[unit] = env
        return env

    def parse(self, text, unit):
        """Parsing dominates a run. A rebuild after a lifter change can reuse
        the trees of unchanged units from the private build directory."""
        if not self.cache:
            return c_parser.CParser().parse(text, unit)
        path = self.cache / (hashlib.sha256((pycparser.__version__ + unit + text).encode()).hexdigest() + ".ast")
        if path.exists():
            return pickle.loads(path.read_bytes())
        ast = c_parser.CParser().parse(text, unit)
        self.cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(pickle.dumps(ast))
        return ast

    def function_row(self, name, scope):
        return self.by_name.get((scope, name)) or self.by_name.get(("global", name))

    def address(self, name, scope):
        r = self.function_row(name, scope)
        if r:
            return int(r["start"], 16)
        if scope != "global" and (scope, name) in self.symbols:
            return self.symbols[(scope, name)]
        if ("symbols", name) in self.symbols:
            return self.symbols[("symbols", name)]
        m = re.search(r"_([0-9A-Fa-f]{8})$", name)
        if m and 0x80000000 <= int(m.group(1), 16) < 0x80800000:
            return int(m.group(1), 16)
        return None

    def direct_call(self, low, target, ft, params, codes, node, whole):
        r = self.function_row(target, low.scope)
        args = "".join(", " + c for c in codes)
        if r is not None:
            low.guest_calls = True  # fallback path when not live
            low.calls_out = max(low.calls_out, slot_count(params))
            low.root.targets[low.path + low.points[id(node), "b"]] = r["start"]
            guest = self.guest_call(low, f"0x{r['start']}u", ft.ret, params, codes, node)
            # Native code takes its arguments directly. Those beyond the fourth
            # are also words of the caller's frame, where a later thread can find them.
            words = self.argument_words(params, codes)[0][4:]
            native = "".join(f"put32(s, s->cpu.r[29] + {16 + 4 * i}u, {w}), " for i, w in enumerate(words))
            if all(size(t) == 4 or isinstance(t, Int) and t.size < 4 for t in params[:4]):
                native += "".join(f"s->cpu.r[{4 + k}] = {w}, " for k, w in whole.items() if k < 4)
            native += f"c_{r['scope']}_{target}(s{args})"
            self.pending.append(((r["scope"], target), ft, params, f"({native})", guest))
            return f"@@LC{len(self.pending) - 1}@@"
        defs = low.env.defs.get(target, [])
        if defs and self.address(target, low.scope) is None:
            # A unit-local definition with no entry of its own was inlined by
            # the original compiler. It runs only as part of its callers.
            need(len(defs) == 1, f"helper {target} not unique")
            helper = self.helper(low, target, defs[0], low.points[id(node), "b"])
            same = ctype(helper.ft.ret) == ctype(ft.ret) and \
                [ctype(t) for _, t in helper.params] == [ctype(t) for t in params]
            need(same, f"helper {target} prototype")
            low.root.inlined.append(low.path + low.points[id(node), "b"])
            return f"h_{helper.tag}(s, fp, k{args})"
        low.guest_calls = True
        addr = self.address(target, low.scope)
        need(addr is not None, f"no address for {target}")
        low.root.targets[low.path + low.points[id(node), "b"]] = f"{addr:08X}"
        return self.guest_call(low, f"0x{addr:08x}u", ft.ret, params, codes, node)

    def helper(self, caller, name, node, site):
        if site in caller.sites:
            return caller.sites[site]
        above = caller
        while above:
            need(above.name != name, f"recursive helper {name}")
            above = above.caller
        try:
            low = Lowerer(caller.unit, caller.env, self, name, node, caller.scope, caller, site)
            prologue, body = low.lower()
            need(not low.extent and not low.mirrored and not low.constants, "leftover place")
        except Unsupported as e:
            raise Unsupported(f"helper {name}: {e}")
        low.text = prologue + body
        caller.sites[site] = low
        caller.guest_calls |= low.guest_calls
        caller.calls_out = max(caller.calls_out, low.calls_out)
        caller.callees |= low.callees
        caller.indirect |= low.indirect
        caller.arrays |= low.arrays
        return low

    @staticmethod
    def argument_words(params, codes):
        """The guest's argument words, and the first two if they are floating point."""
        slot_count(params)
        slots = []
        fp = []
        for i, (p, c) in enumerate(zip(params, codes)):
            words = 2 if size(p) == 8 else 1
            if words == 2 and len(slots) % 2:
                slots.append("0u")
            if isinstance(p, Flt) and i < 2 and isinstance(params[0], Flt):
                reg = 12 if i == 0 else 14
                fp.append((reg, p, c))
                slots.extend(["0u"] * words)
                continue
            if isinstance(p, Flt) and p.size == 4:
                slots.append(f"bits32({c})")
            elif size(p) == 8:
                bits = f"lift_bits64({c})" if isinstance(p, Flt) else f"(uint64_t)({c})"
                slots.extend([f"(Word)({bits} >> 32)", f"(Word){bits}"])
            else:
                slots.append(f"(Word)({c})")
        return slots, fp

    def guest_call(self, low, addr, ret, params, codes, node):
        slots, fp = self.argument_words(params, codes)
        low.calls_out = max(low.calls_out, len(slots))
        n = len(slots)
        regs = ", ".join(slots) if slots else "0u"
        fpinit = ", ".join(f".f{reg} = (double)({c}), .f{reg}w = {p.size}" for reg, p, c in fp)
        call = (f"lift_call(s, {addr}, (const Word[]){{{regs}}}, {n}u, "
                f"(LiftFloat){{{fpinit if fpinit else '0'}}})")
        if isinstance(ret, Void):
            return f"(void){call}"
        if isinstance(ret, Flt) and ret.size == 4:
            return f"real32({call}.f0)"
        if isinstance(ret, Flt):
            return f"lift_pair({call})"
        if size(ret) == 8:
            return f"({ctype(ret)})lift_wide({call})"
        word = f"{call}.v0"
        if isinstance(ret, Int) and ret.size < 4 and node:
            word = low.point(node, "r", U32, word)  # before the caller narrows it
        return f"({ctype(ret)}){word}"

    def read_holds(self, path):
        """Exact functions that stay on the interpreter until a runtime question is
        settled. A row must name its function, so a rename cannot drop a hold."""
        if not path.exists():
            return {}
        known = {(r["scope"], r["start"]): r["name"] for r in self.rows}
        held = {}
        for r in csv.DictReader(path.open(encoding="utf-8"), delimiter="\t"):
            if known.get((r["scope"], r["start"])) != r["name"] or not r["reason"]:
                raise SystemExit(f"{path.name}: {r['start']} does not name a listed function")
            held[r["scope"], r["name"]] = f"held: {r['reason']}"
        return held

    def read_doubts(self, path):
        """Functions that failed a comparison and whose cause is not shown to lie in
        the layout alone. Anything but that one kind keeps the function interpreted."""
        if not path.exists():
            return {}
        known = {(r["scope"], r["start"]): r["name"] for r in self.rows}
        doubts = {}
        for r in csv.DictReader(path.open(encoding="utf-8"), delimiter="\t"):
            name = known.get((r["scope"], r["start"]))
            if not name or not r["reason"]:
                raise SystemExit(f"{path.name}: {r['start']} does not name a listed function")
            if r["kind"] != "layout":
                doubts[r["scope"], name] = f"held: {r['reason']}"
        return doubts

    def lift_all(self):
        candidates = [r for r in self.rows if r["scope"] in self.bank and r["status"] == "match"]
        for r in candidates:
            name, scope, unit = r["name"], r["scope"], r["unit"]
            ident = (scope, name)
            try:
                need(unit in self.units, "missing unit")
                env = self.env(unit, r["compiler"])     # held ones too: their calls still taint callers
                need(ident not in self.holds, self.holds.get(ident, ""))
                need(ident not in self.doubts, self.doubts.get(ident, ""))
                defs = env.defs.get(name, [])
                need(len(defs) == 1, "definition not unique" if defs else "no definition")
                low = Lowerer(unit, env, self, name, defs[0], scope)
                prologue, body = low.lower()
                self.lifted[ident] = dict(ident=ident, row=r, low=low, prologue=prologue, body=body)
                self.order.append(ident)
            except Unsupported as e:
                self.rejected[ident] = str(e)
            except Exception as e:  # pycparser or layout gaps: never silently lift
                self.rejected[ident] = f"lifter: {type(e).__name__}: {e}"
        self.mark_switchers()

    def mark_switchers(self):
        """Functions that may change stacks need a host stack per guest thread.

        Seeds: the scheduler's context assembly and every function with an
        indirect call, whose target is unknown. Taint flows to all callers,
        lifted or interpreted."""
        seeds = {name for (bank, name), a in self.symbols.items()
                 if bank == "symbols" and self.switches[0] <= a < self.switches[1]}
        need(len(seeds) == 4, "review the context-switch assembly")
        graph, tainted = {}, {}
        for r in self.rows:
            if r["scope"] not in self.bank or r["unit"] not in self.envs:
                continue
            env = self.envs[r["unit"]]
            defs = env.defs.get(r["name"], [])
            if len(defs) != 1:
                continue
            direct, indirect = self.expanded_sites(env, r["name"], r["scope"])
            ident = (r["scope"], r["name"])
            graph[ident] = direct
            if indirect:
                tainted[ident] = "indirect call may switch stacks"
            elif direct & seeds:
                tainted[ident] = "may switch stacks"
        callers = {}
        for ident, names in graph.items():
            for name in names:
                callers.setdefault(name, set()).add(ident)
        work = list(tainted)
        while work:
            ident = work.pop()
            for caller in callers.get(ident[1], ()):
                if caller not in tainted:
                    tainted[caller] = f"calls {ident[1]}, which may switch stacks"
                    work.append(caller)
        for ident in tainted:
            if ident in self.lifted:
                self.lifted[ident]["waits"] = True

    def expanded_sites(self, env, name, scope, seen=None):
        """Call sites of a definition, including those of inlined helpers."""
        seen = seen or set()
        seen.add(name)
        direct, indirect = call_sites(env.defs[name][0], env)
        for callee in list(direct):
            if callee in env.defs and len(env.defs[callee]) == 1 and callee not in seen \
                    and self.address(callee, scope) is None:
                more, ind = self.expanded_sites(env, callee, scope, seen)
                direct |= more
                indirect |= ind
        return direct, indirect

    # Emission ---------------------------------------------------------
    def helpers_of(self, low):
        for site in low.sites.values():
            yield site
            yield from self.helpers_of(site)

    def fingerprint(self, info):
        """What a layout describes: the lowered function without its names."""
        low, text = info["low"], []
        for part in (low, *self.helpers_of(low)):
            body = "\n".join(part.text if part.caller else info["prologue"] + info["body"])
            for k, (name, _) in enumerate(part.params):
                body = re.sub(rf"\b{name}\b", f"a{k}", body)
            body = re.sub(r"@@LC(\d+)@@", lambda m: self.pending[int(m[1])][4], body)
            body = re.sub(r"\b[vk]_\w+?_(\d+)\b", r"v\1", body)
            body = re.sub(r"\bh_\w+", "h", body)
            body = re.sub(r"@@IN[\w.]+@@|\"[^\"]*\"", "", body)
            labels = {}
            body = re.sub(r"\bL_\w+", lambda m: labels.setdefault(m[0], f"L{len(labels)}"), body)
            text.append(body)
        return hashlib.sha256("\0".join(text).encode()).hexdigest()[:12]

    def points(self, low, text, layout):
        """Resolve the marks of Lowerer.point in text."""
        token = re.compile("\x01([\\w/]+)(?:=(\\d+))?:(\\w+)\x02|\x03")
        out, stack = [[]], []
        at = 0
        for m in token.finditer(text):
            out[-1].append(text[at:m.start()])
            at = m.end()
            if m[0] != "\x03":
                stack.append(m)
                out.append([])
                continue
            code, mark = "".join(out.pop()), stack.pop()
            out[-1].append(self.at_point(low, mark[1], mark[2], mark[3], code, layout))
        out[-1].append(text[at:])
        return "".join(out[-1])

    def at_point(self, low, name, variable, kind, code, layout):
        root = low.root
        if self.trace:
            names = root.names = getattr(root, "names", [])
            var = f"{low.path}y{variable}" if variable else ""
            names.append((name, var, kind))
            n = len(names)
            if kind == "void":
                code = f"({code + ', ' if code else ''}(void)lift_event(s, @@F@@{n}u, 0))"
            elif kind == "float":
                code = f"real32(lift_event(s, @@F@@{n}u, bits32({code})))"
            else:
                code = f"(({kind})lift_event(s, @@F@@{n}u, (Word)({code})))"
            if not layout:
                return code
        cells = [name, f"{low.path}y{variable}"] if variable else [name]
        cells = [c for c in cells if layout and c in layout.cells]
        writes = [w.replace("@@AT@@", f'"{root.name}.{name}"') for w in layout.at(name)] if layout else []
        if not layout and name.split("/")[-1][0] == "b":
            # Nothing says where the original's call returns. A thread that
            # is saved now must not look resumable.
            writes = ["s->cpu.r[31] = 0x80000000u + RETURN_PC"]
        if not cells and not writes:
            return code or "(void)0"
        if kind == "void":
            return f"({', '.join(([code] if code else []) + writes)}, (void)0)"
        first = f"k[{layout.cells[cells[0]]}]" if cells else f"k[{len(layout.cells)}]"
        word = f"bits32({code})" if kind == "float" else f"(Word)({code})"
        steps = [f"{first} = {word}"] + [f"k[{layout.cells[c]}] = {first}" for c in cells[1:]] + \
            [f"k[{layout.cells[c + '?']}] = 1" for c in cells if c + "?" in layout.cells] + writes
        back = f"real32({first})" if kind == "float" else f"({kind}){first}"
        return f"({', '.join(steps)}, {back})"

    def frame_text(self, tag, info, count, layout):
        """Body and frame-owning entry for a lifted function, with its helpers."""
        low = info["low"]
        ret = ctype(low.ft.ret)
        params = "".join(f", {ctype(t)} {p}" for p, t in low.params)
        names = "".join(f", {p}" for p, _ in low.params)
        ret_kw = "" if ret == "void" else "return "
        out_area = 16 + 4 * max(0, low.calls_out - 4) if low.guest_calls else 0
        # Some originals write past a local array into their register save area.
        # Leave the same room, so that it never reaches the caller's frame.
        spare = SAVE_AREA if low.arrays else 0
        frame = -(-(low.frame + out_area + low.extent + spare) // 8) * 8
        # Locals sit above the outgoing argument area.
        places = [off + out_area for off, _ in low.slots]
        if layout:
            frame, places, aside = layout.frame, [], 0
            for at, (_, size_) in zip(layout.slots, low.slots):
                places.append(f"aside_{aside}" if at is None else at)
                aside += -(-size_ // 8) * 8 if at is None else 0
            need(aside <= frame, "locals beside the frame")
            need(len(layout.slots) == len(low.slots) and low.extent <= frame, "layout of another function")
        low.places, low.size = places, frame
        cells = (len(layout.cells) if layout else 0) + 1

        def text_of(part, lines):
            text = self.resolve_calls("\n".join(lines))
            text = re.sub(r"@@S(\d+)@@", lambda m: str(places[int(m[1])]), text)
            text = re.sub(r"\bfp \+ aside_(\d+)u", r"aside + \1u", text)
            # A layout covers every register that later code finds.
            text = re.sub(r"@@M(\d+)@@", "(void)" if layout or self.trace else r"s->cpu.r[\1] = (Word)", text)
            head = "".join(f"    {ctype(t)} {n};\n" for n, t in part.temps) + \
                "".join(f"    uint8_t {n} = 0;\n" for n in part.flags)
            return head + self.points(part, text, layout)

        beside = "    const Word aside = lift_aside(s, fp);\n    (void)aside;\n" if layout and None in layout.slots else ""
        protos, text = [], []
        for part in self.helpers_of(low):
            sig = f"static {ctype(part.ft.ret)} h_{part.tag}(Machine *s, Word fp, Word *k" + \
                "".join(f", {ctype(t)} {p}" for p, t in part.params) + ")"
            protos.append(sig + ";")
            enter = beside + self.entry(part, layout)
            body = self.after_declarations(part, text_of(part, part.text), enter)
            text += [f"/* inlined {part.name} */", sig, "{", body, *self.end_of(part, f"{low.name}.{part.name}"), "}"]
        protos += [f"static {ret} b_{tag}(Machine *s, Word fp{params});", f"static {ret} {tag}(Machine *s{params});"]
        text += [f"static {ret} b_{tag}(Machine *s, Word fp{params})", "{"]
        text.append(f"    Word k[{cells}];\n    (void)fp, (void)k;" if not layout else f"    Word k[{cells}] = {{0}};\n    (void)fp;")
        head = []
        if low.extent:
            head.append(f"    const Word ep = fp + {frame}u;")
            head += [f"    lift_incoming_slot(s, @@IN{low.name}.{v}@@, ep);" for v, place, _ in low.reads if place < 0]
        body = text_of(low, info["prologue"] + info["body"])
        text.append(self.after_declarations(low, body, "\n".join(head + [beside + self.entry(low, layout)])))
        text += [*self.end_of(low, low.name, self.unreturned.get(info["ident"])), "}"]
        text.append(f"static {ret} {tag}(Machine *s{params})\n{{")
        text.append(f"    lift_count(s, {count});" + (f" lift_entered(s, {count});" if self.trace else ""))
        kept = sorted({*low.mirrored.values(), *low.constants} if not layout and not self.trace else
                      layout.registers if layout else ())
        text += [f"    const Word kept_{r} = s->cpu.r[{r}];" for r in kept]
        back = "".join(f"\n    s->cpu.r[{r}] = kept_{r};" for r in kept)
        need(not kept or frame, "register mirror without a frame")
        if 31 not in kept and (low.guest_calls or low.sites):
            # Its caller, if interpreted, returns through this register.
            text.append("    const Word kept_31 = s->cpu.r[31];")
            back += "\n    s->cpu.r[31] = kept_31;"
        if frame:
            text.append(f"    Word sp = s->cpu.r[29];\n    s->cpu.r[29] = sp - {frame}u;")
            text += [f"    put32(s, sp - {frame - off}u, s->cpu.r[{r}]);" for r, off in (layout.saves if layout else ())]
            if ret == "void":
                text.append(f"    b_{tag}(s, sp - {frame}u{names});\n    s->cpu.r[29] = sp;{back}")
            else:
                text.append(f"    {ret} result = b_{tag}(s, sp - {frame}u{names});\n"
                            f"    s->cpu.r[29] = sp;{back}\n    return result;")
        elif ret == "void":
            text.append(f"    b_{tag}(s, s->cpu.r[29]{names});{back}")
        else:
            text.append(f"    {ret} result = b_{tag}(s, s->cpu.r[29]{names});{back}\n    return result;")
        text.append("}")
        return protos, "\n".join(text).replace("@@F@@", f"{count}u << 13 | ")

    @staticmethod
    def end_of(low, name, value=None):
        """What follows the last statement of a function that returns a value.
        The compiler drops it where that end can't be reached."""
        if isinstance(low.ft.ret, Void):
            return []
        word = f'lift_leftover(s, "{name}.return")' if value is None else f"{0 if value == 'dead' else value:#x}u"
        return [f"    return ({ctype(low.ft.ret)}){word};"]

    @staticmethod
    def after_declarations(low, body, insert):
        lines = body.split("\n")
        n = len(low.temps) + len(low.flags)
        return "\n".join(lines[:n] + ([insert] if insert else []) + lines[n:])

    def entry(self, low, layout):
        """Parameters are points too: the values of the first variables."""
        out = []
        for k, (p, t) in enumerate(low.params):
            if size(t) <= 4:
                n = str(low.variables.index(p)) if p in low.variables else None
                out.append(f"    (void){self.at_point(low, f'{low.path}p{k}', n, ctype(t), p, layout)};")
        out.append(f"    {self.at_point(low, f'{low.path}e', None, 'void', '', layout)};")
        return "\n".join(o for o in out if o != "    (void)0;")

    def emit(self, out):
        idents = sorted(self.order, key=lambda i: int(self.lifted[i]["row"]["start"], 16))
        index = {ident: k for k, ident in enumerate(idents)}
        lines = ["/* Generated by byward/lift/lift.py from matching N64 C. Do not edit. */",
                 '#include <byward/lift.h>', ""]
        protos, wrappers, bodies, stubs = [], [], [], []
        for ident in idents:
            info = self.lifted[ident]
            low, r = info["low"], info["row"]
            scope, name = ident
            ret = ctype(low.ft.ret)
            params = "".join(f", {ctype(t)} {p}" for p, t in low.params)
            names = "".join(f", {p}" for p, _ in low.params)
            protos.append(f"static {ret} c_{scope}_{name}(Machine *s{params});")
            k = index[ident]
            # Wrapper used by other lifted code: native when live, otherwise interpreted.
            call = self.guest_call(low, f"0x{r['start']}u", low.ft.ret, [t for _, t in low.params],
                                   [p for p, _ in low.params], None)
            ret_kw = "" if ret == "void" else "return "
            wrappers.append(f"static {ret} c_{scope}_{name}(Machine *s{params})\n{{\n"
                            f"    if (lift_direct(s, {k})) {{ {ret_kw}n_{scope}_{name}(s{names}); }}\n"
                            f"    else {{ {ret_kw}{call}; }}\n}}")
            layout = self.layouts.get((scope, r["start"]))
            if layout and layout.hash not in ("*", self.fingerprint(info)):
                self.stale.append(ident)
                layout = None
            if layout and any(at < layout.frame - below + -(-n // 4) * 4 and layout.frame - below < at + width
                              for at, width in layout.words for below, n in low.homes):
                # This local lives in the original's frame already. The rule would write it a second time.
                self.twice.append(ident)
                layout = None
            info["exact"] = layout is not None
            p, text = self.frame_text(f"n_{scope}_{name}", info, k, layout)
            protos += p
            bodies.append(f"/* {scope} {r['start']} {name} ({r['unit']}) */\n" + text)
            stubs.append(self.stub(ident, low))
        lines += protos + [""] + wrappers + [""] + bodies + [""] + stubs
        lines.append("static const LiftEntry lift_table[] = {")
        for ident in idents:
            r = self.lifted[ident]["row"]
            ret = self.lifted[ident]["low"].ft.ret
            kind = 0 if isinstance(ret, Void) else 3 if isinstance(ret, Flt) and ret.size == 4 \
                else 4 if isinstance(ret, Flt) else 2 if size(ret) == 8 else 1
            lines.append(f"    {{0x{r['start']}u, 0x{r['end']}u, {self.bank[ident[0]]}, {kind}, {int(self.lifted[ident].get('waits', False))}, {int(r['unit'].startswith('assembly_'))}, {int(self.lifted[ident]['exact'])}, {self.loose(ident)}, "
                         f"e_{ident[0]}_{ident[1]}, \"{ident[1]}\"}},")
        if not idents:
            lines.append("    {0, 0, 0, 0, 0, 0, 0, 0, 0, \"\"},")
        lines.append("};")
        pauses = [f"    {{0x{self.lifted[i]['row']['start']}u, {a}u}}," for i in idents for _, a in self.pauses.get(i, ())]
        lines += ["static const LiftPause lift_pauses[] = {", *(pauses or ["    {0, 0},"]), "};"]
        # What each function reads before writing, for the paired machines.
        lines.append("static const LiftLeftover lift_leftovers[] = {")
        numbers = {}
        for ident in idents:
            r, low = self.lifted[ident]["row"], self.lifted[ident]["low"]
            for v, place, n in low.reads:
                numbers[f"{ident[1]}.{v}"] = len(numbers)
                shared = (*ident, v) in self.shared
                self.shared.discard((*ident, v))
                lines.append(f"    {{0x{r['start']}u, {self.bank[ident[0]]}, {place}, {n}, {int(shared)}, "
                             f"\"{ident[1]}.{v}\"}},")
        need(not self.shared, f"leftovers.tsv rows without a read: {sorted(self.shared)}")
        if not numbers:
            lines.append("    {0, 0, 0, 0, 0, \"\"},")
        lines.append("};")
        lines.append("const LiftModule lift_module = {lift_table, lift_leftovers, lift_pauses, "
                     f"{len(idents)}u, {len(numbers)}u, {len(pauses)}u}};")
        text = re.sub(r"@@IN([\w.]+)@@", lambda m: f"{numbers[m.group(1)]}u", "\n".join(lines) + "\n")
        (out / "lifted.c").write_text(text, encoding="utf-8")

    def describe(self):
        """The points of a traced build and what the probe needs to know."""
        out = []
        for ident in self.order:
            info = self.lifted[ident]
            low, r = info["low"], info["row"]
            out.append(dict(scope=r["scope"], start=r["start"], end=r["end"], name=r["name"],
                            source=self.fingerprint(info), waits=bool(info.get("waits")),
                            params=[repr(t) for _, t in low.params], returns=repr(VOID if self.unreturned.get(ident) == "dead" else low.ft.ret),
                            pointees=[pointee(t) for _, t in low.params],
                            slots=[(at, n) for at, (_, n) in zip(low.places, low.slots)], homes=low.homes, size=low.size,
                            points=getattr(low, "names", []), regions=low.regions,
                            targets=low.targets, inlined=low.inlined,
                            fixed=bool(low.extent or low.inherit or low.bound or low.mirrored or low.constants)))
        return out

    def loose(self, ident):
        layout = self.layouts.get((ident[0], self.lifted[ident]["row"]["start"]))
        return f"(const short[]){{{''.join(f'{x}, ' for x in layout.loose)}-1}}" if self.lifted[ident]["exact"] else "0"

    def resolve_calls(self, text):
        def repl(m):
            ident, ft, params, native, guest = self.pending[int(m.group(1))]
            info = self.lifted.get(ident)
            if info:
                low = info["low"]
                same = ctype(low.ft.ret) == ctype(ft.ret) and \
                    [ctype(t) for _, t in low.params] == [ctype(t) for t in params]
                if same:
                    return native
            return guest
        return re.sub(r"@@LC(\d+)@@", repl, text)

    def stub(self, ident, low):
        scope, name = ident
        reads, slot, fpn = [], 0, 0
        params = [t for _, t in low.params]
        for i, t in enumerate(params):
            words = 2 if size(t) == 8 else 1
            if words == 2 and slot % 2:
                slot += 1
            if isinstance(t, Flt) and i < 2 and isinstance(params[0], Flt):
                reg = 12 if i == 0 else 14
                reads.append(f"real32(s->cpu.f[{reg}])" if t.size == 4 else f"lift_fpair(s, {reg})")
            elif isinstance(t, Flt) and t.size == 4:
                reads.append(f"real32(lift_arg(s, {slot}))")
            elif size(t) == 8:
                v = f"(((uint64_t)lift_arg(s, {slot}) << 32) | lift_arg(s, {slot + 1}))"
                reads.append(f"lift_from_bits64({v})" if isinstance(t, Flt) else f"({ctype(t)}){v}")
            else:
                reads.append(f"({ctype(t)})lift_arg(s, {slot})")
            slot += words
        call = f"n_{scope}_{name}(s{''.join(', ' + r for r in reads)})"
        ret = low.ft.ret
        if isinstance(ret, Void):
            tail = f"    {call};"
        elif isinstance(ret, Flt) and ret.size == 4:
            tail = f"    s->cpu.f[0] = bits32({call});"
        elif isinstance(ret, Flt):
            tail = f"    lift_set_fpair(s, 0, {call});"
        elif size(ret) == 8:
            tail = f"    uint64_t v = (uint64_t){call};\n    s->cpu.r[2] = (Word)(v >> 32);\n    s->cpu.r[3] = (Word)v;"
        else:
            tail = f"    s->cpu.r[2] = (Word){call};"
        return f"static void e_{scope}_{name}(Machine *s)\n{{\n{tail}\n}}"


class Layout:
    """One row of layouts.tsv: where the original keeps what (see README.md)."""

    def __init__(self, row):
        self.hash, self.frame = row["source"], int(row["frame"])
        # A dash: the original keeps this local in registers only, so its
        # address must not show in the frame (see lift_aside).
        self.slots = [None if x == "-" else int(x) for x in row["slots"].split()]
        # A question mark: only some paths store it, by a rule.
        self.registers = [int(x.split("@")[0]) for x in row["saves"].split()]
        self.saves = [tuple(map(int, x.split("@"))) for x in row["saves"].split() if x[-1] != "?"]
        self.loose = [int(x) for x in (row["loose"] or "").split()]
        self.words = []  # (offset, bytes) that the rules set
        self.cells, self.rules, self.orders = {}, {}, {}
        for site in row["calls"].split():
            point, ra = site.split("=")
            self.rules.setdefault(point, []).append(f"s->cpu.r[31] = 0x{ra}u")
        for rule in filter(None, row["rules"].split("; ")):
            point, to, value = rule.split(" ", 2)
            if to == "?":
                self.rules.setdefault(point, []).append("lift_unseen(s, @@AT@@)")
                continue
            point, _, guard = point.partition("?")
            value = self.value(value)
            if to[0] == "$":
                code = f"s->cpu.r[{to[1:]}] = {value}"
            else:
                at, _, n = to[3:].partition(":")
                self.words.append((int(at), int(n or 4)))
                code = f"put{8 * int(n or 4)}(s, fp + {at}u, {value})"
            if guard:
                cell, test, word = re.fullmatch(r"([\w/]+)(?:([=!<>])(\w+)|@[\w/]+)?", guard).groups()
                if "@" in guard:  # did the first of two points come after the second?
                    test = f"k[{self.order(*guard.split('@'))}]"
                elif not test:  # has it been set at all?
                    self.value(cell)
                    test = f"k[{self.cells.setdefault(cell + '?', len(self.cells))}]"
                elif test in "=!":
                    test = f"{self.value(cell)} {test}= 0x{word}u"
                else:
                    test = f"(int32_t){self.value(cell)} {test} 0"
                code = f"({test} ? (void)({code}) : (void)0)"
            self.rules.setdefault(point, []).append(code)

    def order(self, newer, older):
        """A cell that tells which of two points came last. It is set before
        the rules at these points apply."""
        name = f"{newer}@{older}"
        if name not in self.cells:
            self.cells[name] = len(self.cells)
            for point, value in ((newer, 1), (older, 0)):
                self.orders.setdefault(point, []).append(f"k[{self.cells[name]}] = {value}")
        return self.cells[name]

    def at(self, point):
        return [*self.orders.get(point, ()), *self.rules.get(point, ())]

    def value(self, text):
        """`#80111E10`, `sp+40`, a point or variable with an offset, `op(a,b)`."""
        m = re.fullmatch(r"(\w+)\((.*)\)", text)
        if m:
            parts, depth, part = [], 0, ""
            for ch in m[2] + ",":
                if ch == "," and not depth:
                    parts.append(self.value(part))
                    part = ""
                    continue
                depth += {"(": 1, ")": -1}.get(ch, 0)
                part += ch
            return VALUES[m[1]].format(*parts)
        if text[0] == "#":
            return f"0x{text[1:]}u"
        if text[0] == "$":
            return f"s->cpu.r[{text[1:]}]"
        m = re.fullmatch(r"([\w/]+?)([+-]\d+)?", text)
        base = "fp" if m[1] == "sp" else f"k[{self.cells.setdefault(m[1], len(self.cells))}]"
        return f"({base} + {int(m[2]) & 0xffffffff}u)" if m[2] else base


# Values that the source never computes in this form.
VALUES = {"add": "({} + {})", "sub": "({} - {})", "mul": "({} * {})", "sll": "({} << {})", "srl": "({} >> {})",
          "sra": "(Word)((int32_t){} >> {})", "and": "({} & {})", "or": "({} | {})", "xor": "({} ^ {})",
          "nor": "(~({} | {}))", "slt": "(Word)((int32_t){} < (int32_t){})", "sltu": "(Word)({} < {})",
          "lw": "word_at(s, {})", "lh": "(Word)(int16_t)half_at(s, {})", "lhu": "half_at(s, {})",
          "lb": "(Word)(int8_t)byte_at(s, {})", "lbu": "byte_at(s, {})"}


def pointee(t):
    """Bytes behind a pointer parameter, 0 if unknown or not a pointer."""
    try:
        return size(t.to) if isinstance(t, Ptr) else 0
    except Unsupported:
        return 0


def marker_indices(node):
    out = []

    class Visitor(c_ast.NodeVisitor):
        def visit_FuncCall(self, n):
            if isinstance(n.name, c_ast.ID) and n.name.name == "__lift_asm":
                out.append(int(n.args.exprs[0].value))
            self.generic_visit(n)
    Visitor().visit(node)
    return out


def slot_count(params):
    n = 0
    for p in params:
        if size(p) == 8:
            n += n % 2 + 2
        else:
            n += 1
    need(n <= 12, "too many argument words")
    return n


def call_sites(node, env):
    """Names called directly, and whether any call goes through a pointer."""
    class Visitor(c_ast.NodeVisitor):
        def __init__(self):
            self.direct, self.indirect, self.locals = set(), False, set()

        def visit_Decl(self, n):
            if n.name:
                self.locals.add(n.name)
            self.generic_visit(n)

        def visit_FuncCall(self, n):
            name = n.name
            if isinstance(name, c_ast.ID) and name.name in ("__lift_asm", "__lift_bind", "__lift_goto"):
                return
            if isinstance(name, c_ast.ID) and name.name not in self.locals and (
                    name.name in env.functions or name.name not in env.globals):
                self.direct.add(name.name)
            else:
                self.indirect = True
            self.generic_visit(n)
    v = Visitor()
    params = node.decl.type.args.params if node.decl.type.args else []
    v.locals |= {p.name for p in params if getattr(p, "name", None)}
    v.visit(node.body)
    return v.direct, v.indirect


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("root", type=Path)
    parser.add_argument("rules", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--cpp", default=os.environ.get("LIFT_CPP", "gcc"),
                        help="GNU-style C driver used only to preprocess (gcc or clang)")
    parser.add_argument("--trace", type=Path, help="write a build that reports every point, and their names here")
    parser.add_argument("--keep", action="store_true", help="with --trace: also apply the present layouts")
    parser.add_argument("--cache", type=Path, help="keep parsed units here for later runs")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    p = Program(args.root.resolve(), args.rules.resolve(), [args.cpp], args.cache, args.trace and ("layouts" if args.keep else "plain"))
    p.lift_all()
    p.emit(args.out)
    if args.trace:
        args.trace.write_text(json.dumps(p.describe()))
    for scope, name in p.stale:
        print(f"lift: the layout of {scope} {name} describes another version of its source", file=sys.stderr)
    for scope, name in p.twice:
        print(f"lift: the layout of {scope} {name} sets a local that native code keeps in the same place", file=sys.stderr)
    if args.report:
        with args.report.open("w", encoding="utf-8") as f:
            f.write("scope\tstart\tname\tresult\n")
            for r in p.rows:
                ident = (r["scope"], r["name"])
                if ident in p.lifted:
                    f.write(f"{r['scope']}\t{r['start']}\t{r['name']}\tlifted\n")
                elif ident in p.rejected:
                    f.write(f"{r['scope']}\t{r['start']}\t{r['name']}\t{p.rejected[ident]}\n")
    print(f"lifted {len(p.lifted)}, interpreted {len(p.rejected)}", file=sys.stderr)


if __name__ == "__main__":
    main()
