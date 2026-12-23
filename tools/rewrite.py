"""Typed, conservative repairs for the promotion pass. Always recompile."""

import re

# Call-site views only. The first routine receives both byte and word addresses.
# Two old void declarations hide actual uses of v0 in the new callers.
VIEWS = {
    "wess_read_payload": "extern void wess_read_payload(void *, int);",
    "enemy_advance_until_near": "extern int enemy_advance_until_near(short *, int);",
    "animation_step_bounds_stream": "extern int animation_step_bounds_stream(Actor *);",
}

# Indexed ram load in m2c's no-inference mode. Fold the signed low half only
# when the element's width agrees with the index scale.
INDEX = re.compile(
    r"M2C_FIELD\(\(\(([\w.>\[\]-]+) \* ([124])\) \+ (0x80[0-3][0-9A-F]0000)\), "
    r"(u32|int|short|u16|byte|signed char|void \*|M2C_UNK \(\*\*\)\(\)) ?\*?, (-?0x[0-9A-F]+|0)\)"
)
WIDTH = {"byte": 1, "signed char": 1, "short": 2, "u16": 2, "int": 4, "u32": 4,
         "void *": 4, "M2C_UNK (**)()": 4}


def indexed(body, decls, names):
    def replace(m):
        i, scale, high, kind, low = m.groups()
        addr = int(high, 0) + int(low, 0)
        if WIDTH[kind] != int(scale) or addr % int(scale) or not 0x80000000 <= addr < 0x80400000:
            return m[0]
        name = names.get(addr, f"field_{addr:08X}")
        if kind == "M2C_UNK (**)()":
            kind = "Process"
        decls.append(f"extern {kind} {name}[];")
        return f"{name}[{i}]"
    return INDEX.sub(replace, body)


def locals_by_address(body):
    """Only rename declared, address-taken scalar locals, never missing spills."""
    slots = re.findall(r"^    (?:short|int|u16|byte|u32) (sp[0-9A-F]+);$", body, re.M)
    for i, slot in enumerate(slots):
        name = "value" if len(slots) == 1 else f"value{i + 1}"
        if re.search(r"&" + slot + r"\b", body) and not re.search(r"\b" + name + r"\b", body):
            body = re.sub(r"\b" + slot + r"\b", name, body)
    return body


def repair(decls, body, names):
    # Only annotation comments. A diagnostic about an unset register or
    # missing switch must survive to the rejection filter.
    body = re.sub(r"[ \t]*/\* (?:irregular|Duplicate return node #\d+\. Try simplifying control flow for better match) \*/", "", body)
    body = re.sub(r"\bNULL\b", "0", body)
    body = re.sub(r"M2C_FIELD\(\((\w+) \+ 0x801B0000\), void \(\*\*\)\(\), -0x1B80\)",
                  r"(\1 + 0x801B0000)->unk-1B80", body)
    body = indexed(locals_by_address(body), decls, names)
    # A fixed width in an inferred prototype describes the register view.
    # Do not replace unsupported instructions or type a missing expression.
    out = []
    for d in decls:
        d = d.replace("M2C_UNK ", "? ", 1) if d.startswith("extern M2C_UNK ") else d
        if re.match(r"extern [\w? *]+\w+\(", d):
            d = d.replace("M2C_UNK", "int")
        out.append(d)
    return out, body


FIELD = re.compile(r"M2C_FIELD\((\w+), (int|u32|short|u16|byte|signed char) \*, (0x[0-9A-F]+|\d+)\)")


def fields(body):
    """Preserve signedness and byte offsets. Never scale a typed pointer twice."""
    def access(m):
        base, kind, off = m.groups()
        offset = int(off, 0)
        if offset % WIDTH[kind]:
            return m[0]
        return f"(*({kind} *)((byte *){base} + 0x{offset:X}))"

    body = body.replace("M2C_FIELD(M2C_FIELD(arg0, void **, 0x34), byte *, 1)",
                        "(*(byte **)((byte *)arg0 + 0x34))[1]")
    body = body.replace("M2C_FIELD(g_current_controller, Controller **, 0x68C)",
                        "g_current_controller->field68C")
    body = body.replace("M2C_FIELD(g_current_controller, void **, 0x650)",
                        "g_current_controller->field650")
    body = re.sub(r"M2C_FIELD\((strike_lists_by_kind\[[^]]+\]), int \*, 0x4C\)", r"\1->strike19", body)
    body = body.replace("M2C_FIELD(M2C_FIELD(*(void **)0x800BA54C, void **, 0xC), int *, 0x20)",
                        "sequence_state->table->entries")
    body = body.replace("M2C_FIELD(((arg0 * 0x3C) + scene_trigger), int *, 0x1C)",
                        "scene_trigger[arg0 * 15 + 7]")
    body = body.replace("M2C_FIELD(((scene_trigger[arg0 * 15 + 7] * 0xB8) + scene_floors), int *, 4)",
                        "*(int *)(scene_floors + scene_trigger[arg0 * 15 + 7] * 0xB8 + 4)")
    return FIELD.sub(access, body)


def variants(body, asm):
    """Try alternate signed comparison and narrow call views only on relevant instructions."""
    if ("scene_trigger[arg0 * 15 + 7]" in body and body.count(" - view_height_above_floor") == 2
            and "player_actor->y" in body):
        saved = body.replace("int temp_v1;", "int temp_v1, origin;\n    byte *player;")
        saved = saved.replace("player_actor", "player").replace(" - view_height_above_floor", " - origin")
        saved = saved.replace("player->y", "*(int *)(player + 0x30)")
        yield "snapshot", saved.replace("        temp_v1 =",
            "        origin = view_height_above_floor;\n        player = (byte *)player_actor;\n        temp_v1 =")
    if "slti " in asm:
        signed = re.sub(r"\((field_\w+ - field_\w+)\) ([<>])", r"(int) (\1) \2", body)
        if signed != body:
            yield "signed", signed
    if "lhu " in asm:
        unsigned = re.sub(r"short (value\d*);", r"u16 \1;", body)
        if unsigned != body:
            yield "unsigned", unsigned
    if "andi " in asm:
        narrow = re.sub(r"\b(arg\d+) & 0xFFFF", r"(u16) \1", body)
        if narrow != body:
            yield "narrow", narrow


def call_views(body, decls, asm):
    """Use observed register widths, even if a maintained callee ignores high bits."""
    if "animation_step_primary_at_word(arg0 & 0xFFFF, arg1 & 0xFFFF)" in body and asm.count("andi") >= 2:
        decls = ["extern void animation_step_primary_at_word(u16, u16);" if "animation_step_primary_at_word(" in d else d for d in decls]
    if ("actor_push_from_opponent(0x30000);" in body and
            re.search(r"lui\s+\$a0, 0x3\s+lui\s+\$a1, 0x3\s+jal\s+actor_push_from_opponent\s+addu\s+\$a2, \$zero, \$zero", asm)):
        body = body.replace("actor_push_from_opponent(0x30000);", "actor_push_from_opponent(0x30000, 0x30000, 0);")
        decls = ["extern void actor_push_from_opponent(int, int, int);" if "actor_push_from_opponent(" in d else d for d in decls]
    if "sequence_state->table->entries" in body and re.search(r"move\s+\$v0, \$zero", asm):
        body = re.sub(r"^void (func_\w+\()", r"int \1", body)
        body = body.replace("return;", "return 0;").replace("    wess_claim_slot(", "    return wess_claim_slot(")
    opaque = re.fullmatch(r"M2C_UNK \*(\w+)\(int arg0\)\n\{\n    return &(field_\w+);\n\}\n", body)
    if opaque:
        body = body.replace("M2C_UNK *", "void *").replace("return &", "return ")
        decls = [f"extern byte {opaque[2]}[];" if d == f"extern ? {opaque[2]};" else d for d in decls]
    return decls, body


def preserved_argument(body, decls, asm):
    # Stock actor_clear_motion and its only callee at 8002B1EC leave a0
    # untouched. No generic assumption about caller-saved registers is valid.
    old = "action_exit(M2C_ERROR(/* Read from unset register $a0 */));"
    if (old in body and "actor_clear_motion(g_current_controller->actor);\n    " + old in body
            and re.search(r"jal\s+func_8002B1C0\s+sh\s+\$zero, 0x6AA\(\$v0\)\s+jal\s+action_exit\s+nop", asm)):
        decls.append("extern void call_800328FC_live_a0(void);")
        return body.replace(old, "call_800328FC_live_a0();")
    return body
