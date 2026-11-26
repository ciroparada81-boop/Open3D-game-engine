#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <set>
#include <GL/freeglut.h>
#include "primitives.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

struct Model {
    std::vector<float> data;
    int count = 0;
};

inline std::map<std::string, Model> modelCache;

struct Object {
    std::string type;
    float x = 0, y = 0, z = 0;
    float rx = 0, ry = 0, rz = 0;
    float sx = 1, sy = 1, sz = 1;
    float r = 1, g = 1, b = 1;
    float spinX = 0, spinY = 0, spinZ = 0;
    bool visible = true;
    bool wire = false;
    GLuint tex = 0;
    float tileX = 1, tileY = 1;
    float scrollU = 0, scrollV = 0;
    float offU = 0, offV = 0;
    float vx = 0, vy = 0, vz = 0;
    float life = -1;
    std::string model;

    // colisiones
    float radius = 0.5f;
    bool  collBox = false;        // true = usar caja AABB
    float boxX = 0.5f, boxY = 0.5f, boxZ = 0.5f;
    int   collCount = 0;
    std::string lastCollided;
};

struct KeyRule {
    unsigned char key;
    std::string action;
    std::string target;
    float a, b, c;
};

struct CollRule {
    std::string a;
    std::string b;
    std::string response;
    float cr = 1, cg = 0, cb = 0;
};

inline std::map<std::string, Object> scene;
inline std::vector<KeyRule> keyRules;
inline std::vector<CollRule> collRules;
inline bool keysDown[256] = {false};

inline float bgR = 0, bgG = 0, bgB = 0;
inline float camX = 0, camY = 0, camZ = 0;
inline float camYaw = 0, camPitch = 0;
inline bool  mouseLookOn = false;
inline float mouseSens = 0.15f;

inline std::map<std::string, float> vars;
inline bool inUpdate = false;
inline int  nextHandle = 1;

// niebla
inline bool  fogOn = false;
inline float fogR = 0, fogG = 0, fogB = 0;
inline float fogStart = 10, fogEnd = 50;

struct TextItem {
    float x, y;
    float r, g, b;
    std::string str;
};
inline std::vector<TextItem> texts;
inline float textR = 1, textG = 1, textB = 1;
inline bool  lightOn = false;
inline float lightX = 0, lightY = 1, lightZ = 0;
inline float ambR = 0.2f, ambG = 0.2f, ambB = 0.2f;

inline bool isShape(const std::string& w) {
    return w == "cube" || w == "sphere" || w == "cone" ||
           w == "plane" || w == "pyramid" || w == "cylinder";
}

inline unsigned char keyFromName(const std::string& s) {
    if (s == "space") return ' ';
    return s.empty() ? 0 : s[0];
}

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline std::string cleanArg(const std::string& raw) {
    std::string item = trim(raw);
    if (item.size() >= 2 && item.front() == '"' && item.back() == '"')
        item = item.substr(1, item.size() - 2);
    return item;
}

// "1, x + 2, random(1, 5)"
inline std::vector<std::string> splitArgs(const std::string& s) {
    std::vector<std::string> out;
    if (trim(s).empty()) return out;

    std::string item;
    int depth = 0;
    bool inQuote = false;
    for (char c : s) {
        if (c == '"') inQuote = !inQuote;
        if (!inQuote) {
            if (c == '(') depth++;
            if (c == ')') depth--;
            if (c == ',' && depth == 0) {
                out.push_back(cleanArg(item));
                item.clear();
                continue;
            }
        }
        item += c;
    }
    out.push_back(cleanArg(item));
    return out;
}

inline void need(const std::vector<std::string>& a, size_t n, const std::string& what) {
    if (a.size() != n)
        throw std::runtime_error(what + " needs " + std::to_string(n) + " values");
}

inline std::string resolveName(const std::string& name) {
    if (scene.count(name)) return name;
    auto it = vars.find(name);
    if (it != vars.end()) {
        std::string h = "_obj" + std::to_string((int)it->second);
        if (scene.count(h)) return h;
    }
    return name;
}

inline float createAnonymous(const Object& o) {
    int id = nextHandle++;
    scene["_obj" + std::to_string(id)] = o;
    return (float)id;
}

struct Expr {
    const std::string& s;
    size_t p = 0;
    Expr(const std::string& str) : s(str) {}

    void ws() { while (p < s.size() && std::isspace((unsigned char)s[p])) p++; }

    bool eat(const char* t) {
        ws();
        size_t n = std::strlen(t);
        if (s.compare(p, n, t) == 0) { p += n; return true; }
        return false;
    }

    float parse() {
        float v = orExpr();
        ws();
        if (p < s.size())
            throw std::runtime_error("unexpected '" + s.substr(p, 1) + "' in '" + s + "'");
        return v;
    }

    float orExpr() {
        float v = andExpr();
        while (eat("||")) { float r = andExpr(); v = (v != 0 || r != 0); }
        return v;
    }
    float andExpr() {
        float v = cmpExpr();
        while (eat("&&")) { float r = cmpExpr(); v = (v != 0 && r != 0); }
        return v;
    }
    float cmpExpr() {
        float v = addExpr();
        if (eat("<=")) return v <= addExpr();
        if (eat(">=")) return v >= addExpr();
        if (eat("==")) return v == addExpr();
        if (eat("!=")) return v != addExpr();
        if (eat("<"))  return v <  addExpr();
        if (eat(">"))  return v >  addExpr();
        return v;
    }
    float addExpr() {
        float v = mulExpr();
        while (true) {
            if (eat("+"))      v += mulExpr();
            else if (eat("-")) v -= mulExpr();
            else break;
        }
        return v;
    }
    float mulExpr() {
        float v = unary();
        while (true) {
            if (eat("*")) v *= unary();
            else if (eat("/")) {
                float d = unary();
                if (d == 0) throw std::runtime_error("division by zero in '" + s + "'");
                v /= d;
            }
            else break;
        }
        return v;
    }
    float unary() {
        if (eat("-")) return -unary();
        if (eat("!")) return unary() == 0;
        return primary();
    }

    std::string readIdent() {
        size_t q = p;
        while (q < s.size() && (std::isalnum((unsigned char)s[q]) || s[q] == '_')) q++;
        if (q == p) throw std::runtime_error("name expected in '" + s + "'");
        std::string id = s.substr(p, q - p);
        p = q;
        return id;
    }

    float primary() {
        ws();
        if (p >= s.size())
            throw std::runtime_error("expression ends too early: '" + s + "'");

        if (s[p] == '(') {
            p++;
            float v = orExpr();
            if (!eat(")")) throw std::runtime_error("missing ')' in '" + s + "'");
            return v;
        }

        if (std::isdigit((unsigned char)s[p]) || s[p] == '.') {
            size_t used = 0;
            float v = 0;
            try { v = std::stof(s.substr(p), &used); }
            catch (...) { throw std::runtime_error("bad number in '" + s + "'"); }
            p += used;
            return v;
        }

        if (std::isalpha((unsigned char)s[p]) || s[p] == '_') {
            std::string id = readIdent();
            ws();
            if (p < s.size() && s[p] == '(') return callFunction(id);
            if (p < s.size() && s[p] == '.') {
                p++;
                return property(id, readIdent());
            }
            auto it = vars.find(id);
            if (it == vars.end())
                throw std::runtime_error("unknown variable '" + id + "'");
            return it->second;
        }

        throw std::runtime_error("unexpected '" + s.substr(p, 1) + "' in '" + s + "'");
    }

    float property(const std::string& id, const std::string& prop) {
        if (id == "camera") {
            if (prop == "x") return camX;
            if (prop == "y") return camY;
            if (prop == "z") return camZ;
            if (prop == "yaw") return camYaw;
            if (prop == "pitch") return camPitch;
            throw std::runtime_error("camera has no '" + prop + "'");
        }
        auto it = scene.find(resolveName(id));
        if (it == scene.end())
            throw std::runtime_error("object '" + id + "' does not exist");
        const Object& o = it->second;
        if (prop == "x") return o.x;
        if (prop == "y") return o.y;
        if (prop == "z") return o.z;
        if (prop == "rx") return o.rx;
        if (prop == "ry") return o.ry;
        if (prop == "rz") return o.rz;
        throw std::runtime_error("objects have no '" + prop + "' (use x, y, z, rx, ry, rz)");
    }

    // key("w"), abs(x), sin(x), cos(x), sqrt(x), min(a,b), max(a,b), random(a,b)
    float callFunction(const std::string& id) {
        p++;   // the '('

        if (id == "key" || id == "clone" || id == "collided" || id == "countcollisions") {
            // these take a "text"
            ws();
            if (p >= s.size() || s[p] != '"')
                throw std::runtime_error(id + " needs a \"text\", like " + id + "(\"w\")");
            size_t e = s.find('"', p + 1);
            if (e == std::string::npos) throw std::runtime_error("missing closing quote in '" + s + "'");
            std::string k = s.substr(p + 1, e - p - 1);
            p = e + 1;
            if (!eat(")")) throw std::runtime_error("missing ')' in '" + s + "'");

            if (id == "key") return keysDown[keyFromName(k)] ? 1.0f : 0.0f;

            if (id == "collided") {
                auto it = scene.find(resolveName(k));
                if (it == scene.end()) return 0;
                return it->second.collCount > 0 ? 1.0f : 0.0f;
            }
            if (id == "countcollisions") {
                auto it = scene.find(resolveName(k));
                if (it == scene.end()) return 0;
                return (float)it->second.collCount;
            }

            // clone("name"): a copy of an existing object
            auto src = scene.find(resolveName(k));
            if (src == scene.end()) throw std::runtime_error("object '" + k + "' does not exist");
            Object copy = src->second;
            copy.life = -1;                            // the copy lives until deleted
            return createAnonymous(copy);
        }

        std::vector<float> args;
        if (!eat(")")) {
            while (true) {
                args.push_back(orExpr());
                if (eat(",")) continue;
                if (eat(")")) break;
                throw std::runtime_error("missing ')' in " + id + "(...)");
            }
        }

        auto count = [&](size_t n) {
            if (args.size() != n)
                throw std::runtime_error(id + " needs " + std::to_string(n) + " values");
        };

        // cube(), sphere(), cone()...: a new object, returns its handle
        if (isShape(id)) {
            count(0);
            Object o;
            o.type = id;
            return createAnonymous(o);
        }

        const float DEG = 3.14159265f / 180.0f;
        if (id == "abs")    { count(1); return std::fabs(args[0]); }
        if (id == "sin")    { count(1); return std::sin(args[0] * DEG); }   // degrees, like Blitz
        if (id == "cos")    { count(1); return std::cos(args[0] * DEG); }
        if (id == "sqrt")   { count(1); return std::sqrt(args[0]); }
        if (id == "min")    { count(2); return std::fmin(args[0], args[1]); }
        if (id == "max")    { count(2); return std::fmax(args[0], args[1]); }
        if (id == "random") {
            count(2);
            return args[0] + (args[1] - args[0]) * (std::rand() / (float)RAND_MAX);
        }
        throw std::runtime_error("unknown function '" + id + "'");
    }
};

inline float evalExpr(const std::string& s) {
    Expr e(s);
    return e.parse();
}

inline float num(const std::vector<std::string>& a, size_t i) {
    return evalExpr(a[i]);
}

inline bool tryAssignment(const std::string& st) {
    size_t p = 0;
    auto isId = [&](size_t i) {
        return i < st.size() && (std::isalnum((unsigned char)st[i]) || st[i] == '_');
    };
    auto skipWs = [&]() { while (p < st.size() && std::isspace((unsigned char)st[p])) p++; };

    while (isId(p)) p++;
    std::string name = st.substr(0, p);
    if (name.empty() || std::isdigit((unsigned char)name[0])) return false;

    skipWs();
    bool isVar = false;
    if (name == "var" && isId(p)) {
        size_t n0 = p;
        while (isId(p)) p++;
        name = st.substr(n0, p - n0);
        isVar = true;
        skipWs();
    }

    char op = 0;
    if (p < st.size() && st[p] == '=' && !(p + 1 < st.size() && st[p + 1] == '=')) {
        op = '='; p++;
    }
    else if (p + 1 < st.size() && st[p + 1] == '=' &&
             (st[p] == '+' || st[p] == '-' || st[p] == '*' || st[p] == '/')) {
        op = st[p]; p += 2;
    }
    else {
        if (isVar) throw std::runtime_error("'var " + name + "' needs '= value'");
        return false;
    }

    if (isVar && op != '=') throw std::runtime_error("use '=' to declare a variable");

    float value = evalExpr(st.substr(p));

    if (isVar) { vars[name] = value; return true; }

    auto it = vars.find(name);
    if (it == vars.end())
        throw std::runtime_error("unknown variable '" + name + "' (declare it first: var " + name + " = 0;)");

    if (op == '=') it->second = value;
    if (op == '+') it->second += value;
    if (op == '-') it->second -= value;
    if (op == '*') it->second *= value;
    if (op == '/') {
        if (value == 0) throw std::runtime_error("division by zero");
        it->second /= value;
    }
    return true;
}

inline std::map<std::string, GLuint> textureCache;

inline GLuint loadTexture(const std::string& file) {
    if (textureCache.count(file)) return textureCache[file];

    int w, h, channels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(file.c_str(), &w, &h, &channels, 4);
    if (!data)
        throw std::runtime_error("cannot load '" + file + "': " + stbi_failure_reason());

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);

    textureCache[file] = id;
    return id;
}

inline Model& loadOBJ(const std::string& file) {
    if (modelCache.count(file)) return modelCache[file];

    std::ifstream f(file);
    if (!f) throw std::runtime_error("cannot open model '" + file + "'");

    std::vector<float> pos, uv;
    Model m;
    std::string line;

    while (std::getline(f, line)) {
        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "v") {
            float x, y, z; ss >> x >> y >> z;
            pos.push_back(x); pos.push_back(y); pos.push_back(z);
        }
        else if (cmd == "vt") {
            float u, v; ss >> u >> v;
            uv.push_back(u); uv.push_back(v);
        }
        else if (cmd == "f") {
            std::vector<std::pair<int,int>> face;
            std::string tok;
            while (ss >> tok) {
                int vi = 0, ti = 0;
                size_t s1 = tok.find('/');
                vi = std::stoi(tok.substr(0, s1));
                if (s1 != std::string::npos) {
                    size_t s2 = tok.find('/', s1 + 1);
                    std::string t = tok.substr(s1 + 1, s2 == std::string::npos ? std::string::npos : s2 - s1 - 1);
                    if (!t.empty()) ti = std::stoi(t);
                }
                face.push_back({vi, ti});
            }

            int nPos = pos.size() / 3;
            int nUv  = uv.size() / 2;

            for (size_t i = 1; i + 1 < face.size(); i++) {
                const std::pair<int,int>* tri[3] = { &face[0], &face[i], &face[i + 1] };

                for (auto* p : tri) {
                    int vi = p->first;
                    vi = (vi > 0) ? vi - 1 : nPos + vi;
                    if (vi < 0 || vi >= nPos)
                        throw std::runtime_error("model '" + file + "': face uses vertex " +
                            std::to_string(p->first) + " but only " + std::to_string(nPos) + " exist");

                    m.data.push_back(pos[vi*3 + 0]);
                    m.data.push_back(pos[vi*3 + 1]);
                    m.data.push_back(pos[vi*3 + 2]);

                    int ti = p->second;
                    float u = 0, v = 0;
                    if (ti != 0) {
                        ti = (ti > 0) ? ti - 1 : nUv + ti;
                        if (ti >= 0 && ti < nUv) { u = uv[ti*2]; v = uv[ti*2 + 1]; }
                    }
                    m.data.push_back(u);
                    m.data.push_back(v);

                    m.data.push_back(0); m.data.push_back(0); m.data.push_back(0);  // hueco para la normal
                    m.count++;
                }

                size_t base = m.data.size() - 24;
                float* A = &m.data[base];
                float* B = &m.data[base + 8];
                float* C = &m.data[base + 16];
                float ux = B[0]-A[0], uy = B[1]-A[1], uz = B[2]-A[2];
                float vx = C[0]-A[0], vy = C[1]-A[1], vz = C[2]-A[2];
                float nx = uy*vz - uz*vy, ny = uz*vx - ux*vz, nz = ux*vy - uy*vx;
                float len = std::sqrt(nx*nx + ny*ny + nz*nz);
                if (len > 0) { nx /= len; ny /= len; nz /= len; }
                for (int k = 0; k < 3; k++) {
                    float* P = &m.data[base + k*8];
                    P[5] = nx; P[6] = ny; P[7] = nz;
                }
            }
        }
    }

    modelCache[file] = m;
    return modelCache[file];
}


inline void runStatement(const std::string& st) {
    if (tryAssignment(st)) return;

    size_t open = st.find('(');

    if (open == std::string::npos) {
        std::istringstream ss(st);
        std::string type, name;
        ss >> type >> name;
        if (!isShape(type) || name.empty())
            throw std::runtime_error("I don't understand '" + st + "'");
        scene[name].type = type;
        return;
    }

    size_t close = st.rfind(')');
    if (close == std::string::npos || close < open)
        throw std::runtime_error("missing ')'");

    std::string head = trim(st.substr(0, open));
    std::vector<std::string> a = splitArgs(st.substr(open + 1, close - open - 1));
    size_t dot = head.find('.');

    if (dot == std::string::npos) {
        if (head == "background") {
            need(a, 3, "background");
            bgR = num(a, 0); bgG = num(a, 1); bgB = num(a, 2);
        }
        else if (head.rfind("model", 0) == 0) {
            std::istringstream hs(head);
            std::string kw, name;
            hs >> kw >> name;
            need(a, 1, "model");
            if (name.empty()) throw std::runtime_error("model needs a name");
            loadOBJ(a[0]);
            scene[name].type = "model";
            scene[name].model = a[0];
        }
        else if (head == "camera") {
            need(a, 3, "camera");
            camX = num(a, 0); camY = num(a, 1); camZ = num(a, 2);
        }
        else if (head == "repeat") {
            need(a, 7, "repeat");
            int n = (int)num(a, 0);
            std::string type = a[1], prefix = a[2];
            if (!isShape(type)) throw std::runtime_error("unknown shape '" + type + "'");
            for (int i = 0; i < n; i++) {
                std::string name = prefix + std::to_string(i + 1);
                scene[name].type = type;
                scene[name].x = num(a, 3) + i * num(a, 6);
                scene[name].y = num(a, 4);
                scene[name].z = num(a, 5);
            }
        }
        else if (head == "light") {
            need(a, 3, "light");
            lightX = num(a,0); lightY = num(a,1); lightZ = num(a,2);
            lightOn = true;
        }
        else if (head == "ambient") {
            need(a, 3, "ambient");
            ambR = num(a,0); ambG = num(a,1); ambB = num(a,2);
        }
        else if (head == "mouselook") {
            need(a, 1, "mouselook");
            mouseSens = num(a, 0);
            mouseLookOn = true;
        }
        else if (head == "fog") {
            need(a, 5, "fog");
            fogR = num(a,0); fogG = num(a,1); fogB = num(a,2);
            fogStart = num(a,3); fogEnd = num(a,4);
            fogOn = true;
        }
        else if (head == "collisions") {
            if (a.size() < 3)
                throw std::runtime_error("collisions needs at least: objA, objB, response");
            CollRule rule;
            rule.a = a[0];
            rule.b = a[1];
            rule.response = a[2];
            if (rule.response == "color") {
                if (a.size() != 6)
                    throw std::runtime_error("collisions(..., \"color\", r, g, b) needs 6 values");
                rule.cr = num(a, 3);
                rule.cg = num(a, 4);
                rule.cb = num(a, 5);
            }
            collRules.push_back(rule);
        }
        else if (head == "clearcollisions") {
            collRules.clear();
        }
        else if (head == "textcolor") {
            need(a, 3, "textcolor");
            textR = num(a,0); textG = num(a,1); textB = num(a,2);
        }
        else if (head == "text") {
            if (inUpdate) throw std::runtime_error("text must be outside update { }");
            need(a, 3, "text");
            TextItem t;
            t.x = num(a, 0); t.y = num(a, 1);
            t.r = textR; t.g = textG; t.b = textB;
            t.str = a[2];
            texts.push_back(t);
        }
        else throw std::runtime_error("unknown function '" + head + "'");
        return;
    }

    std::string name = head.substr(0, dot);
    std::string method = head.substr(dot + 1);

    if (name == "camera") {
        if (method == "rotate") {
            need(a, 2, method);
            camYaw = num(a, 0);
            camPitch = num(a, 1);
            return;
        }
        if (method != "keymove")
            throw std::runtime_error("camera only supports keymove and rotate");
        need(a, 4, method);
        KeyRule rule;
        rule.key = keyFromName(a[0]);
        rule.action = "move";
        rule.target = "camera";
        rule.a = num(a, 1); rule.b = num(a, 2); rule.c = num(a, 3);
        keyRules.push_back(rule);
        return;
    }

    name = resolveName(name);
    if (!scene.count(name))
        throw std::runtime_error("object '" + head.substr(0, dot) + "' does not exist");
    Object& o = scene[name];

    if (method == "position")      { need(a, 3, method); o.x = num(a,0); o.y = num(a,1); o.z = num(a,2); }
    else if (method == "color")    { need(a, 3, method); o.r = num(a,0); o.g = num(a,1); o.b = num(a,2); }
    else if (method == "rotate")   { need(a, 3, method); o.rx = num(a,0); o.ry = num(a,1); o.rz = num(a,2); }
    else if (method == "spin")     { need(a, 3, method); o.spinX = num(a,0); o.spinY = num(a,1); o.spinZ = num(a,2); }
    else if (method == "scale") {
        if (a.size() == 1)      { o.sx = o.sy = o.sz = num(a, 0); }
        else if (a.size() == 3) { o.sx = num(a,0); o.sy = num(a,1); o.sz = num(a,2); }
        else throw std::runtime_error("scale needs 1 or 3 values");
    }
    else if (method == "wire")     { need(a, 1, method); o.wire = (num(a, 0) != 0); }
    else if (method == "velocity") { need(a, 3, method); o.vx = num(a,0); o.vy = num(a,1); o.vz = num(a,2); }
    else if (method == "life")     { need(a, 1, method); o.life = num(a,0); if (o.life < 0) o.life = 0; }
    else if (method == "move")     { need(a, 3, method); o.x += num(a,0); o.y += num(a,1); o.z += num(a,2); }
    else if (method == "turn")     { need(a, 3, method); o.rx += num(a,0); o.ry += num(a,1); o.rz += num(a,2); }
    else if (method == "hide")     { o.visible = false; }
    else if (method == "show")     { o.visible = true; }
    else if (method == "copy")     { need(a, 1, method); scene[a[0]] = o; }
    else if (method == "delete")   { scene.erase(name); }
    else if (method == "texture")  { need(a, 1, method); o.tex = loadTexture(a[0]); }
    else if (method == "tile")     { need(a, 2, method); o.tileX = num(a,0); o.tileY = num(a,1); }
    else if (method == "scroll")   { need(a, 2, method); o.scrollU = num(a,0); o.scrollV = num(a,1); }
    else if (method == "radius") {
        need(a, 1, method);
        o.radius = num(a, 0);
        if (o.radius < 0.01f) o.radius = 0.01f;
        o.collBox = false;
    }
    else if (method == "collbox") {
        need(a, 3, method);
        o.collBox = true;
        o.boxX = std::fmax(0.01f, num(a, 0));
        o.boxY = std::fmax(0.01f, num(a, 1));
        o.boxZ = std::fmax(0.01f, num(a, 2));
    }
    else if (method == "collsize") {
        need(a, 3, method);
        o.collBox = true;
        o.boxX = std::fmax(0.01f, num(a, 0) * 0.5f);
        o.boxY = std::fmax(0.01f, num(a, 1) * 0.5f);
        o.boxZ = std::fmax(0.01f, num(a, 2) * 0.5f);
    }
    else if (method == "keymove" || method == "keycolor") {
        if (inUpdate) throw std::runtime_error(method + " must be outside update { }");
        need(a, 4, method);
        KeyRule rule;
        rule.key = keyFromName(a[0]);
        rule.action = (method == "keymove") ? "move" : "color";
        rule.target = name;
        rule.a = num(a, 1); rule.b = num(a, 2); rule.c = num(a, 3);
        keyRules.push_back(rule);
    }
    else throw std::runtime_error("unknown method '" + method + "'");
}


struct Stmt {
    enum Kind { SIMPLE, IF, UPDATE } kind = SIMPLE;
    std::string text;
    int line = 0;
    std::vector<Stmt> thenBody;
    std::vector<Stmt> elseBody;
};

inline std::vector<Stmt> updateBlocks;
inline std::set<std::string> reportedErrors;

inline void reportError(int line, const std::string& msg) {
    std::string full = "Line " + std::to_string(line) + ": " + msg;
    if (reportedErrors.insert(full).second)
        std::cerr << full << "\n";
}

struct Parser {
    const std::string& s;
    size_t p = 0;
    int line = 1;
    Parser(const std::string& text) : s(text) {}

    bool atEnd() const { return p >= s.size(); }

    void skipSpace() {
        while (p < s.size() && std::isspace((unsigned char)s[p])) {
            if (s[p] == '\n') line++;
            p++;
        }
    }

    std::string peekIdent() const {
        size_t q = p;
        while (q < s.size() && (std::isalnum((unsigned char)s[q]) || s[q] == '_')) q++;
        return s.substr(p, q - p);
    }

    char charAfter(const std::string& id) const {
        size_t q = p + id.size();
        while (q < s.size() && std::isspace((unsigned char)s[q])) q++;
        return q < s.size() ? s[q] : '\0';
    }

    void skipBlock() {
        int depth = 0;
        bool inQuote = false;
        while (p < s.size()) {
            char c = s[p++];
            if (c == '\n') line++;
            if (c == '"') inQuote = !inQuote;
            if (inQuote) continue;
            if (c == '{') depth++;
            if (c == '}' && --depth <= 0) return;
        }
    }

    std::vector<Stmt> parseBlock(bool nested) {
        std::vector<Stmt> out;
        while (true) {
            skipSpace();
            if (atEnd()) {
                if (nested) reportError(line, "missing '}'");
                break;
            }
            if (s[p] == '}') {
                p++;
                if (!nested) { reportError(line, "unexpected '}'"); continue; }
                break;
            }
            Stmt st;
            if (parseStatement(st)) out.push_back(st);
        }
        return out;
    }

    bool parseStatement(Stmt& st) {
        st.line = line;
        std::string id = peekIdent();
        char next = id.empty() ? '\0' : charAfter(id);

        if (id == "if" && next == '(') return parseIf(st);

        if (id == "update" && next == '{') {
            p += id.size();
            skipSpace();
            p++;
            st.kind = Stmt::UPDATE;
            st.thenBody = parseBlock(true);
            return true;
        }

        return parseSimple(st);
    }

    bool parseIf(Stmt& st) {
        p += 2;
        skipSpace();
        size_t start = p;
        int depth = 0;
        bool inQuote = false;
        for (; p < s.size(); p++) {
            char c = s[p];
            if (c == '\n') line++;
            if (c == '"') inQuote = !inQuote;
            if (inQuote) continue;
            if (c == '(') depth++;
            if (c == ')' && --depth == 0) break;
        }
        if (p >= s.size()) { reportError(st.line, "missing ')' in if"); return false; }

        st.kind = Stmt::IF;
        st.text = trim(s.substr(start + 1, p - start - 1));
        p++;
        skipSpace();
        if (p >= s.size() || s[p] != '{') {
            reportError(st.line, "if needs a { } block");
            return false;
        }
        p++;
        st.thenBody = parseBlock(true);

        size_t saveP = p; int saveLine = line;
        skipSpace();
        if (peekIdent() == "else") {
            p += 4;
            skipSpace();
            if (peekIdent() == "if" && charAfter("if") == '(') {
                Stmt inner;
                inner.line = line;
                if (parseStatement(inner)) st.elseBody.push_back(inner);
            }
            else if (p < s.size() && s[p] == '{') {
                p++;
                st.elseBody = parseBlock(true);
            }
            else reportError(line, "else needs a { } block");
        }
        else { p = saveP; line = saveLine; }
        return true;
    }

    bool parseSimple(Stmt& st) {
        size_t start = p;
        int startLine = line;
        bool inQuote = false;

        while (p < s.size()) {
            char c = s[p];
            if (c == '"') inQuote = !inQuote;
            if (!inQuote) {
                if (c == ';') {
                    st.text = trim(s.substr(start, p - start));
                    st.line = startLine;
                    p++;
                    return !st.text.empty();
                }
                if (c == '}') break;
                if (c == '{') {
                    reportError(startLine, "unknown block '" + trim(s.substr(start, p - start)) + "'");
                    skipBlock();
                    return false;
                }
            }
            if (c == '\n') line++;
            p++;
        }
        reportError(startLine, "missing ';' at the end of: " + trim(s.substr(start, p - start)));
        return false;
    }
};

inline void execBlock(const std::vector<Stmt>& block);

inline void execStmt(const Stmt& st) {
    try {
        if (st.kind == Stmt::IF) {
            if (evalExpr(st.text) != 0) execBlock(st.thenBody);
            else                        execBlock(st.elseBody);
        }
        else if (st.kind == Stmt::SIMPLE) {
            runStatement(st.text);
        }
        else {
            reportError(st.line, "update { } can only be at the top level");
        }
    } catch (const std::exception& e) {
        std::string msg = e.what();
        if (st.kind == Stmt::SIMPLE && st.text.find('\n') != std::string::npos)
            msg += "  (is a ';' missing at the end of a line above?)";
        reportError(st.line, msg);
    }
}

inline void execBlock(const std::vector<Stmt>& block) {
    for (const Stmt& st : block) execStmt(st);
}

inline void loadGame(const std::string& file) {
    std::ifstream f(file);
    if (!f) {
        std::cerr << "Cannot open " << file << "\n";
        return;
    }

    scene.clear();
    lightOn = false;
    mouseLookOn = false;
    camYaw = camPitch = 0;
    fogOn = false;
    texts.clear();
    textR = textG = textB = 1;
    keyRules.clear();
    collRules.clear();
    nextHandle = 1;
    vars.clear();
    vars["dt"] = 0;
    vars["time"] = 0;
    updateBlocks.clear();
    reportedErrors.clear();
    inUpdate = false;
    std::srand((unsigned)std::time(nullptr));

    std::string text, line;
    while (std::getline(f, line)) {
        bool inQuote = false;
        for (size_t i = 0; i < line.size(); i++) {
            if (line[i] == '"') inQuote = !inQuote;
            if (!inQuote && line[i] == '/' && i + 1 < line.size() && line[i + 1] == '/') {
                line = line.substr(0, i);
                break;
            }
        }
        text += line + "\n";
    }

    Parser parser(text);
    std::vector<Stmt> program = parser.parseBlock(false);
    for (const Stmt& st : program) {
        if (st.kind == Stmt::UPDATE) updateBlocks.push_back(st);
        else execStmt(st);
    }
}

inline void lookAround(int dx, int dy) {
    camYaw   -= dx * mouseSens;
    camPitch -= dy * mouseSens;
    if (camPitch >  89) camPitch =  89;
    if (camPitch < -89) camPitch = -89;
}

inline void updateGame(float dt) {
    vars["dt"] = dt;
    vars["time"] += dt;

    for (auto it = scene.begin(); it != scene.end(); ) {
        Object& o = it->second;
        o.rx += o.spinX * dt;
        o.ry += o.spinY * dt;
        o.rz += o.spinZ * dt;

        o.x += o.vx * dt;
        o.y += o.vy * dt;
        o.z += o.vz * dt;

        o.offU = std::fmod(o.offU + o.scrollU * dt, 1.0f);
        o.offV = std::fmod(o.offV + o.scrollV * dt, 1.0f);

        if (o.life >= 0) {
            o.life -= dt;
            if (o.life < 0) { it = scene.erase(it); continue; }
        }
        ++it;
    }

    for (const KeyRule& k : keyRules) {
        if (k.action != "move" || !keysDown[k.key]) continue;

        if (k.target == "camera") {
            float rad = camYaw * 3.14159265f / 180.0f;
            float sn = std::sin(rad), cs = std::cos(rad);
            camX += ( k.a * cs + k.c * sn) * dt;
            camY += k.b * dt;
            camZ += (-k.a * sn + k.c * cs) * dt;
        }
        else if (scene.count(k.target)) {
            Object& o = scene[k.target];
            o.x += k.a * dt;
            o.y += k.b * dt;
            o.z += k.c * dt;
        }
    }

    for (auto& pair : scene) {
        pair.second.collCount = 0;
        pair.second.lastCollided.clear();
    }

    std::vector<std::string> toDelete;

    auto applyResponse = [&](Object& A, const std::string& nameA,
                             float nx, float ny, float nz, float overlap,
                             const CollRule& rule, const std::string& nameB) {
        A.collCount++;
        A.lastCollided = nameB;
        if (rule.response == "stop") {
            A.x += nx * overlap; A.y += ny * overlap; A.z += nz * overlap;
            A.vx = A.vy = A.vz = 0;
        }
        else if (rule.response == "slide") {
            A.x += nx * overlap; A.y += ny * overlap; A.z += nz * overlap;
            float vDotN = A.vx*nx + A.vy*ny + A.vz*nz;
            if (vDotN < 0) {
                A.vx -= vDotN * nx;
                A.vy -= vDotN * ny;
                A.vz -= vDotN * nz;
            }
        }
        else if (rule.response == "bounce") {
            A.x += nx * overlap; A.y += ny * overlap; A.z += nz * overlap;
            float vDotN = A.vx*nx + A.vy*ny + A.vz*nz;
            A.vx -= 2.f * vDotN * nx;
            A.vy -= 2.f * vDotN * ny;
            A.vz -= 2.f * vDotN * nz;
        }
        else if (rule.response == "kill" || rule.response == "delete") {
            toDelete.push_back(nameA);
        }
        else if (rule.response == "color") {
            A.r = rule.cr; A.g = rule.cg; A.b = rule.cb;
        }
    };

    for (const CollRule& rule : collRules) {
        std::string nameA = resolveName(rule.a);
        std::string nameB = resolveName(rule.b);
        if (!scene.count(nameA) || !scene.count(nameB) || nameA == nameB) continue;

        Object& A = scene[nameA];
        Object& B = scene[nameB];

        float nx = 0, ny = 0, nz = 0, overlap = 0;
        bool hit = false;

        if (!A.collBox && !B.collBox) {
            float dx = A.x - B.x, dy = A.y - B.y, dz = A.z - B.z;
            float distSq = dx*dx + dy*dy + dz*dz;
            float minDist = A.radius + B.radius;
            if (distSq < minDist * minDist) {
                float dist = std::sqrt(distSq);
                if (dist < 0.0001f) { dist = 0.0001f; dx = 1; dy = 0; dz = 0; }
                nx = dx / dist; ny = dy / dist; nz = dz / dist;
                overlap = minDist - dist;
                hit = true;
            }
        }
        else if (!A.collBox && B.collBox) {
            float cx = std::fmax(B.x - B.boxX, std::fmin(A.x, B.x + B.boxX));
            float cy = std::fmax(B.y - B.boxY, std::fmin(A.y, B.y + B.boxY));
            float cz = std::fmax(B.z - B.boxZ, std::fmin(A.z, B.z + B.boxZ));
            float dx = A.x - cx, dy = A.y - cy, dz = A.z - cz;
            float distSq = dx*dx + dy*dy + dz*dz;
            if (distSq < A.radius * A.radius) {
                float dist = std::sqrt(distSq);
                if (dist < 0.0001f) {
                    float ox = A.radius + B.boxX - std::fabs(A.x - B.x);
                    float oy = A.radius + B.boxY - std::fabs(A.y - B.y);
                    float oz = A.radius + B.boxZ - std::fabs(A.z - B.z);
                    if (ox <= oy && ox <= oz) { nx = (A.x > B.x) ? 1.f : -1.f; overlap = ox; }
                    else if (oy <= oz) { ny = (A.y > B.y) ? 1.f : -1.f; overlap = oy; }
                    else { nz = (A.z > B.z) ? 1.f : -1.f; overlap = oz; }
                } else {
                    nx = dx / dist; ny = dy / dist; nz = dz / dist;
                    overlap = A.radius - dist;
                }
                hit = true;
            }
        }
        else if (A.collBox && !B.collBox) {
            float cx = std::fmax(A.x - A.boxX, std::fmin(B.x, A.x + A.boxX));
            float cy = std::fmax(A.y - A.boxY, std::fmin(B.y, A.y + A.boxY));
            float cz = std::fmax(A.z - A.boxZ, std::fmin(B.z, A.z + A.boxZ));
            float dx = B.x - cx, dy = B.y - cy, dz = B.z - cz;
            float distSq = dx*dx + dy*dy + dz*dz;
            if (distSq < B.radius * B.radius) {
                float dist = std::sqrt(distSq);
                if (dist < 0.0001f) {
                    float ox = B.radius + A.boxX - std::fabs(B.x - A.x);
                    float oy = B.radius + A.boxY - std::fabs(B.y - A.y);
                    float oz = B.radius + A.boxZ - std::fabs(B.z - A.z);
                    if (ox <= oy && ox <= oz) { nx = (A.x > B.x) ? 1.f : -1.f; overlap = ox; }
                    else if (oy <= oz) { ny = (A.y > B.y) ? 1.f : -1.f; overlap = oy; }
                    else { nz = (A.z > B.z) ? 1.f : -1.f; overlap = oz; }
                } else {
                    nx = -dx / dist; ny = -dy / dist; nz = -dz / dist;
                    overlap = B.radius - dist;
                }
                hit = true;
            }
        }
        else {
            float dx = A.x - B.x, dy = A.y - B.y, dz = A.z - B.z;
            float ox = (A.boxX + B.boxX) - std::fabs(dx);
            float oy = (A.boxY + B.boxY) - std::fabs(dy);
            float oz = (A.boxZ + B.boxZ) - std::fabs(dz);
            if (ox > 0 && oy > 0 && oz > 0) {
                if (ox <= oy && ox <= oz) { nx = (dx > 0) ? 1.f : -1.f; overlap = ox; }
                else if (oy <= oz) { ny = (dy > 0) ? 1.f : -1.f; overlap = oy; }
                else { nz = (dz > 0) ? 1.f : -1.f; overlap = oz; }
                hit = true;
            }
        }

        if (!hit) continue;

        scene[nameB].collCount++;
        scene[nameB].lastCollided = nameA;
        applyResponse(A, nameA, nx, ny, nz, overlap, rule, nameB);
    }

    for (const std::string& name : toDelete) scene.erase(name);

    inUpdate = true;
    for (const Stmt& b : updateBlocks) execBlock(b.thenBody);
    inUpdate = false;
}

inline void keyPressed(unsigned char key) {
    keysDown[key] = true;
    for (const KeyRule& k : keyRules) {
        if (k.action == "color" && k.key == key && scene.count(k.target)) {
            Object& o = scene[k.target];
            o.r = k.a; o.g = k.b; o.b = k.c;
        }
    }
}

inline void keyReleased(unsigned char key) {
    keysDown[key] = false;
}

inline void drawShape(const Object& o) {
    if (o.type == "cube")     dibujarCubo(o.r, o.g, o.b);
    if (o.type == "sphere")   dibujarEsfera(0.5f, o.r, o.g, o.b);
    if (o.type == "cone")     dibujarCono(0.5f, 1.0f, o.r, o.g, o.b);
    if (o.type == "plane")    dibujarPlano(o.r, o.g, o.b);
    if (o.type == "pyramid")  dibujarPiramide(o.r, o.g, o.b);
    if (o.type == "cylinder") dibujarCilindro(0.5f, 1.0f, o.r, o.g, o.b);

    if (o.type == "model") {
        const Model& m = modelCache[o.model];
        glColor3f(o.r, o.g, o.b);
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < m.count; i++) {
            const float* v = &m.data[i * 8];
            glNormal3f(v[5], v[6], v[7]);
            glTexCoord2f(v[3], v[4]);
            glVertex3f(v[0], v[1], v[2]);
        }
        glEnd();
    }
}

inline void drawObject(const Object& o) {
    if (!o.visible) return;

    glPushMatrix();
    glTranslatef(o.x, o.y, o.z);
    glRotatef(o.rx, 1, 0, 0);
    glRotatef(o.ry, 0, 1, 0);
    glRotatef(o.rz, 0, 0, 1);
    glScalef(o.sx, o.sy, o.sz);

    if (o.tex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, o.tex);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glTranslatef(o.offU, o.offV, 0);
        glScalef(o.tileX, o.tileY, 1);
        glMatrixMode(GL_MODELVIEW);
    }

    if (o.wire) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawShape(o);
    if (o.wire) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    if (o.tex) glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

inline void drawScene() {
    if (fogOn) {
        float fc[4] = {fogR, fogG, fogB, 1};
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogfv(GL_FOG_COLOR, fc);
        glFogf(GL_FOG_START, fogStart);
        glFogf(GL_FOG_END, fogEnd);
    } else {
        glDisable(GL_FOG);
    }

    if (lightOn) {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_NORMALIZE);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

        float amb[4]   = {ambR, ambG, ambB, 1};
        float pos[4]   = {lightX, lightY, lightZ, 0};
        float white[4] = {1, 1, 1, 1};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
        glLightfv(GL_LIGHT0, GL_POSITION, pos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, white);
    }

    for (auto& pair : scene)
        drawObject(pair.second);

    if (lightOn) glDisable(GL_LIGHTING);
}

inline std::string formatNumber(float v) {
    if (std::fabs(v - std::round(v)) < 0.0001f)
        return std::to_string((long long)std::llround(v));
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", v);
    return buf;
}

inline std::string fillVariables(const std::string& str) {
    std::string out;
    for (size_t i = 0; i < str.size(); i++) {
        if (str[i] != '{') { out += str[i]; continue; }
        size_t close = str.find('}', i);
        if (close == std::string::npos) { out += str.substr(i); break; }
        try {
            out += formatNumber(evalExpr(str.substr(i + 1, close - i - 1)));
        } catch (const std::exception&) {
            out += "?";
        }
        i = close;
    }
    return out;
}

inline void drawTexts() {
    if (texts.empty()) return;

    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);

    for (const TextItem& t : texts) {
        glColor3f(t.r, t.g, t.b);
        glRasterPos2f(t.x, h - t.y - 18);
        std::string shown = fillVariables(t.str);
        glutBitmapString(GLUT_BITMAP_HELVETICA_18, (const unsigned char*)shown.c_str());
    }

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
