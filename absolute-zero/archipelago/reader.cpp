/* A bounded tree for one player file or a single option entered in the
 * editor. Event parsing lets us refuse references before any expansion. */
#include "reader.h"
#include "player_yaml.h"
#include <yaml.h>
#include <algorithm>
#include <cstring>

namespace player {
[[noreturn]] void fail(const string &reason) { throw std::runtime_error(reason); }

string Node::scalar() const
{
    if (kind != Scalar) fail("Expected a single value.");
    return text;
}

const Node *Node::find(const string &key) const
{
    for (size_t i = 0; i < keys.size(); ++i)
        if (keys[i] == key) return &children[i];
    return nullptr;
}

string quote(const string &text)
{
    string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else if (c < 32 || c == 127) fail("Unexpected control character.");
        else out += static_cast<char>(c);
    }
    return out + '"';
}

string Node::flow() const
{
    if (kind == Scalar) {
        if (!quoted && (text == "true" || text == "false" || text == "null" ||
                        (!text.empty() && text.find_first_not_of("0123456789") == string::npos))) return text;
        return quote(text);
    }
    string out = kind == Map ? "{" : "[";
    for (size_t i = 0; i < children.size(); ++i) {
        if (i) out += ", ";
        if (kind == Map) out += quote(keys[i]) + ": ";
        out += children[i].flow();
    }
    return out + (kind == Map ? "}" : "]");
}

namespace {
struct Reader {
    yaml_parser_t parser{};
    yaml_event_t event{};
    unsigned nodes = 0;

    Reader(const char *data, size_t bytes)
    {
        if (!bytes || bytes > PLAYER_FILE || std::memchr(data, 0, bytes)) fail("Choose a UTF-8 YAML file up to 64 KiB.");
        if (!yaml_parser_initialize(&parser)) fail("Not enough memory for YAML.");
        yaml_parser_set_input_string(&parser, reinterpret_cast<const unsigned char *>(data), bytes);
    }
    ~Reader()
    {
        yaml_event_delete(&event);
        yaml_parser_delete(&parser);
    }
    yaml_event_type_t next()
    {
        yaml_event_delete(&event);
        if (!yaml_parser_parse(&parser, &event))
            fail("Check YAML syntax on line " + std::to_string(parser.problem_mark.line + 1) + ".");
        return event.type;
    }
    Node read(unsigned depth)
    {
        Node n;
        if (depth > 12 || ++nodes > 8192) fail("The player file is too complex.");
        if (event.type == YAML_SCALAR_EVENT && !event.data.scalar.anchor && !event.data.scalar.tag) {
            n.text.assign(reinterpret_cast<const char *>(event.data.scalar.value), event.data.scalar.length);
            if (n.text.find('\0') != string::npos) fail("Unexpected zero byte.");
            n.quoted = event.data.scalar.style != YAML_PLAIN_SCALAR_STYLE;
            return n;
        }
        if (event.type == YAML_MAPPING_START_EVENT && !event.data.mapping_start.anchor && !event.data.mapping_start.tag)
            n.kind = Node::Map;
        else if (event.type == YAML_SEQUENCE_START_EVENT && !event.data.sequence_start.anchor && !event.data.sequence_start.tag)
            n.kind = Node::List;
        else fail("Use ordinary YAML values without anchors, aliases or tags.");
        while (next() != (n.kind == Node::Map ? YAML_MAPPING_END_EVENT : YAML_SEQUENCE_END_EVENT)) {
            if (n.kind == Node::Map) {
                string key = read(depth + 1).scalar();
                if (key.empty() || n.find(key)) fail("Empty or duplicate key " + key);
                n.keys.push_back(key);
                next();
            }
            n.children.push_back(read(depth + 1));
        }
        return n;
    }
};
}

Node parse(const char *data, size_t bytes)
{
    Reader r(data, bytes);
    if (r.next() != YAML_STREAM_START_EVENT || r.next() != YAML_DOCUMENT_START_EVENT) fail("Expected one player.");
    r.next();
    Node root = r.read(0);
    if (r.next() != YAML_DOCUMENT_END_EVENT || r.next() != YAML_STREAM_END_EVENT) fail("Choose a single player document.");
    return root;
}
}
