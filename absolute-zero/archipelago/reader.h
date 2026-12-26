#ifndef AZ_PLAYER_READER_H
#define AZ_PLAYER_READER_H
#include <stdexcept>
#include <string>
#include <vector>

namespace player {
using std::string;
struct Node {
    enum Kind { Scalar, Map, List } kind = Scalar;
    string text;
    bool quoted = false;
    std::vector<string> keys;
    std::vector<Node> children;
    string scalar() const;
    string flow() const;
    const Node *find(const string &key) const;
};
[[noreturn]] void fail(const string &reason);
string quote(const string &text);
Node parse(const char *data, size_t bytes);
}
#endif
