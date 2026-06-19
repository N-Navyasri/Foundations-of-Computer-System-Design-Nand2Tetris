#include <bits/stdc++.h>
#include <filesystem>
using namespace std;

class Tokenizer {
public:
    enum Type { T_KEYWORD, T_SYMBOL, T_IDENTIFIER, T_INT_CONST, T_STRING_CONST, T_EOF };
    Tokenizer(const string &text) : src(removeComments(text)), pos(0) { advance(); }

    Tokenizer(const string &filename, bool fromFile) {
        ifstream in(filename);
        if (!in) throw runtime_error("Cannot open file: " + filename);
        string s((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        src = removeComments(s); pos = 0; advance();
    }

    Type type() const { return curType; }
    string token() const { return cur; }
    bool hasMore() const { return curType != T_EOF; }

    void advance() {
        skipWhitespace();
        if (pos >= src.size()) { curType = T_EOF; cur.clear(); return; }
        char c = src[pos];

        if (c == '"') {
            ++pos;
            string out;
            while (pos < src.size() && src[pos] != '"') { out.push_back(src[pos++]); }
            if (pos < src.size() && src[pos] == '"') ++pos;
            curType = T_STRING_CONST; cur = out; return;
        }

        static const string syms = "{}()[].,;+-*/&|<>=~";
        if (syms.find(c) != string::npos) {
            curType = T_SYMBOL; cur = string(1, c); ++pos; return;
        }

        if (isdigit((unsigned char)c)) {
            string out;
            while (pos < src.size() && isdigit((unsigned char)src[pos])) out.push_back(src[pos++]);
            curType = T_INT_CONST; cur = out; return;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            string out;
            while (pos < src.size() && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) out.push_back(src[pos++]);
            static const unordered_set<string> keywords = {
                "class","constructor","function","method","field","static","var",
                "int","char","boolean","void","true","false","null","this",
                "let","do","if","else","while","return"
            };
            if (keywords.count(out)) curType = T_KEYWORD; else curType = T_IDENTIFIER;
            cur = out; return;
        }

        ++pos;
        advance();
    }

private:
    string src;
    size_t pos;
    Type curType;
    string cur;

    static string removeComments(const string &s) {
        string r = s;
        size_t p = 0;
        while ((p = r.find("/*", p)) != string::npos) {
            size_t q = r.find("*/", p+2);
            if (q == string::npos) { r.erase(p); break; }
            r.erase(p, q-p+2);
        }
        string out; out.reserve(r.size());
        istringstream iss(r);
        string line;
        while (getline(iss, line)) {
            size_t t = line.find("//");
            if (t != string::npos) line.erase(t);
            out += line + '\n';
        }
        return out;
    }

    void skipWhitespace() {
        while (pos < src.size() && isspace((unsigned char)src[pos])) ++pos;
    }
};

enum Kind { K_STATIC, K_FIELD, K_ARG, K_VAR, K_NONE };

struct SymInfo {
    string type;
    Kind kind;
    int index;
    SymInfo() = default;
    SymInfo(string t, Kind k, int i): type(move(t)), kind(k), index(i) {}
};

class SymbolTable {
    unordered_map<string, SymInfo> classScope;
    unordered_map<string, SymInfo> subScope;
    int idxStatic = 0;
    int idxField = 0;
    int idxArg = 0;
    int idxVar = 0;
public:
    void startSubroutine() { subScope.clear(); idxArg = 0; idxVar = 0; }

    void define(const string &name, const string &type, Kind kind) {
        SymInfo si(type, kind, 0);
        switch(kind) {
            case K_STATIC: si.index = idxStatic++; classScope[name] = si; break;
            case K_FIELD:  si.index = idxField++;  classScope[name] = si; break;
            case K_ARG:    si.index = idxArg++;    subScope[name] = si; break;
            case K_VAR:    si.index = idxVar++;    subScope[name] = si; break;
            default: break;
        }
    }

    SymInfo* resolve(const string &name) {
        if (subScope.count(name)) return &subScope[name];
        if (classScope.count(name)) return &classScope[name];
        return nullptr;
    }

    int varCount(Kind k) const {
        switch(k) {
            case K_STATIC: return idxStatic;
            case K_FIELD:  return idxField;
            case K_ARG:    return idxArg;
            case K_VAR:    return idxVar;
            default: return 0;
        }
    }
};

class VMWriter {
    vector<string> lines;
public:
    void writePush(const string &seg, int idx) { lines.push_back("push " + seg + " " + to_string(idx)); }
    void writePop(const string &seg, int idx)  { lines.push_back("pop "  + seg + " " + to_string(idx)); }
    void writeArithmetic(const string &cmd)    { lines.push_back(cmd); }
    void writeLabel(const string &l) { lines.push_back("label " + l); }
    void writeGoto(const string &l)  { lines.push_back("goto " + l); }
    void writeIf(const string &l)    { lines.push_back("if-goto " + l); }
    void writeCall(const string &name, int n) { lines.push_back("call " + name + " " + to_string(n)); }
    void writeFunction(const string &name, int n) { lines.push_back("function " + name + " " + to_string(n)); }
    void writeReturn() { lines.push_back("return"); }

    void writeToFile(const string &path) const {
        ofstream out(path);
        if (!out) throw runtime_error("Cannot write VM file: " + path);
        for (auto &l : lines) out << l << "\n";
    }
};

class CompilationEngine {
    Tokenizer tk;
    VMWriter vm;
    SymbolTable st;
    string className;
    int labelCount = 0;

public:
    CompilationEngine(const string &filename)
      : tk(filename, true) {}

    void compileToFile(const string &outVmPath) {
        compileClass();
        vm.writeToFile(outVmPath);
    }

private:
    string newLabel(const string &base) { return base + "_" + to_string(labelCount++); }

    void compileClass() {
        expectKeyword("class");
        className = expectIdentifier();
        expectSymbol("{");
        while (peekIsKeyword("static") || peekIsKeyword("field")) compileClassVarDec();
        while (peekIsKeyword("constructor") || peekIsKeyword("function") || peekIsKeyword("method")) compileSubroutine();
        expectSymbol("}");
    }

    void compileClassVarDec() {
        string kind = expectAnyTokenAsString();
        string type = expectAnyTokenAsString();
        string name = expectIdentifier();
        st.define(name, type, kind == "static" ? K_STATIC : K_FIELD);
        while (peekIsSymbol(",")) { expectSymbol(","); name = expectIdentifier(); st.define(name, type, kind == "static" ? K_STATIC : K_FIELD); }
        expectSymbol(";");
    }

    void compileSubroutine() {
        string subKind = expectAnyTokenAsString();
        string returnType = expectAnyTokenAsString();
        string subName = expectIdentifier();
        st.startSubroutine();
        if (subKind == "method") {
            st.define("this", className, K_ARG);
        }
        expectSymbol("(");
        compileParameterList();
        expectSymbol(")");
        expectSymbol("{");
        while (peekIsKeyword("var")) compileVarDec();
        int nLocals = st.varCount(K_VAR);
        string fullName = className + "." + subName;
        vm.writeFunction(fullName, nLocals);

        if (subKind == "constructor") {
            int fields = st.varCount(K_FIELD);
            vm.writePush("constant", fields);
            vm.writeCall("Memory.alloc", 1);
            vm.writePop("pointer", 0);
        } else if (subKind == "method") {
            vm.writePush("argument", 0);
            vm.writePop("pointer", 0);
        }

        compileStatements();
        expectSymbol("}");
    }

    void compileParameterList() {
        if (peekIsSymbol(")")) return;
        string type = expectAnyTokenAsString();
        string name = expectIdentifier();
        st.define(name, type, K_ARG);
        while (peekIsSymbol(",")) { expectSymbol(","); type = expectAnyTokenAsString(); name = expectIdentifier(); st.define(name, type, K_ARG); }
    }

    void compileVarDec() {
        expectKeyword("var");
        string type = expectAnyTokenAsString();
        string name = expectIdentifier();
        st.define(name, type, K_VAR);
        while (peekIsSymbol(",")) { expectSymbol(","); name = expectIdentifier(); st.define(name, type, K_VAR); }
        expectSymbol(";");
    }

    void compileStatements() {
        while (true) {
            if (peekIsKeyword("let")) compileLet();
            else if (peekIsKeyword("if")) compileIf();
            else if (peekIsKeyword("while")) compileWhile();
            else if (peekIsKeyword("do")) compileDo();
            else if (peekIsKeyword("return")) compileReturn();
            else break;
        }
    }

    void compileLet() {
        expectKeyword("let");
        string varName = expectIdentifier();
        bool isArray = false;
        if (peekIsSymbol("[")) {
            expectSymbol("[");
            compileExpression();
            expectSymbol("]");
            SymInfo* si = st.resolve(varName);
            if (!si) throw runtime_error("Unknown variable in let array: " + varName);
            writePushForSymbol(*si);
            vm.writeArithmetic("add");
            isArray = true;
        }
        expectSymbol("=");
        compileExpression();
        expectSymbol(";");
        if (isArray) {
            vm.writePop("temp", 0);  
            vm.writePop("pointer", 1); 
            vm.writePush("temp", 0);
            vm.writePop("that", 0);
        } else {
            SymInfo* si = st.resolve(varName);
            if (!si) throw runtime_error("Unknown variable in let: " + varName);
            writePopForSymbol(*si);
        }
    }

    void compileIf() {
        expectKeyword("if");
        expectSymbol("(");
        compileExpression();
        expectSymbol(")");
        string lTrue = newLabel("IF_TRUE");
        string lFalse = newLabel("IF_FALSE");
        string lEnd = newLabel("IF_END");
        vm.writeIf(lTrue);
        vm.writeGoto(lFalse);
        vm.writeLabel(lTrue);
        expectSymbol("{");
        compileStatements();
        expectSymbol("}");
        if (peekIsKeyword("else")) {
            vm.writeGoto(lEnd);
            vm.writeLabel(lFalse);
            expectKeyword("else");
            expectSymbol("{");
            compileStatements();
            expectSymbol("}");
            vm.writeLabel(lEnd);
        } else {
            vm.writeLabel(lFalse);
        }
    }

    void compileWhile() {
        expectKeyword("while");
        string lExp = newLabel("WHILE_EXP");
        string lEnd = newLabel("WHILE_END");
        vm.writeLabel(lExp);
        expectSymbol("(");
        compileExpression();
        expectSymbol(")");
        vm.writeArithmetic("not");
        vm.writeIf(lEnd);
        expectSymbol("{");
        compileStatements();
        expectSymbol("}");
        vm.writeGoto(lExp);
        vm.writeLabel(lEnd);
    }

    void compileDo() {
        expectKeyword("do");
        compileSubroutineCall();
        expectSymbol(";");
        vm.writePop("temp", 0);
    }

    void compileReturn() {
        expectKeyword("return");
        if (!peekIsSymbol(";")) compileExpression();
        else vm.writePush("constant", 0);
        expectSymbol(";");
        vm.writeReturn();
    }

    void compileExpression() {
        compileTerm();
        static unordered_set<string> ops = { "+","-","*","/","&","|","<",">","=" };
        while (tk.type() != Tokenizer::T_EOF && ops.count(tk.token())) {
            string op = tk.token();
            tk.advance();
            compileTerm();
            if (op == "+") vm.writeArithmetic("add");
            else if (op == "-") vm.writeArithmetic("sub");
            else if (op == "&") vm.writeArithmetic("and");
            else if (op == "|") vm.writeArithmetic("or");
            else if (op == "<") vm.writeArithmetic("lt");
            else if (op == ">") vm.writeArithmetic("gt");
            else if (op == "=") vm.writeArithmetic("eq");
            else if (op == "*") vm.writeCall("Math.multiply", 2);
            else if (op == "/") vm.writeCall("Math.divide", 2);
        }
    }

    void compileTerm() {
        if (tk.type() == Tokenizer::T_INT_CONST) {
            vm.writePush("constant", stoi(tk.token()));
            tk.advance(); return;
        }
        if (tk.type() == Tokenizer::T_STRING_CONST) {
            string s = tk.token();
            vm.writePush("constant", (int)s.size());
            vm.writeCall("String.new", 1);
            for (unsigned char ch : s) {
                vm.writePush("constant", (int)ch);
                vm.writeCall("String.appendChar", 2);
            }
            tk.advance(); return;
        }
        if (tk.type() == Tokenizer::T_KEYWORD) {
            string k = tk.token();
            if (k == "true") { vm.writePush("constant", 0); vm.writeArithmetic("not"); tk.advance(); return; }
            if (k == "false" || k == "null") { vm.writePush("constant", 0); tk.advance(); return; }
            if (k == "this") { vm.writePush("pointer", 0); tk.advance(); return; }
        }
        if (tk.type() == Tokenizer::T_SYMBOL && tk.token() == "(") {
            expectSymbol("(");
            compileExpression();
            expectSymbol(")");
            return;
        }
        if (tk.type() == Tokenizer::T_SYMBOL && (tk.token() == "-" || tk.token() == "~")) {
            string op = tk.token(); tk.advance();
            compileTerm();
            if (op == "-") vm.writeArithmetic("neg"); else vm.writeArithmetic("not");
            return;
        }
        if (tk.type() == Tokenizer::T_IDENTIFIER) {
            string id = tk.token();
            tk.advance();
            if (peekIsSymbol("[")) {
                expectSymbol("[");
                compileExpression();
                expectSymbol("]");
                SymInfo* si = st.resolve(id);
                if (!si) throw runtime_error("Unknown var in array term: " + id);
                writePushForSymbol(*si);
                vm.writeArithmetic("add");
                vm.writePop("pointer", 1);
                vm.writePush("that", 0);
                return;
            } else if (peekIsSymbol("(") || peekIsSymbol(".")) {
                compileSubroutineCallWithName(id);
                return;
            } else {
                SymInfo* si = st.resolve(id);
                if (!si) throw runtime_error("Unknown identifier: " + id);
                writePushForSymbol(*si);
                return;
            }
        }
        throw runtime_error("Unexpected term token: " + tk.token());
    }

    void compileSubroutineCall() {
        string id = expectIdentifier();
        compileSubroutineCallWithName(id);
    }

    void compileSubroutineCallWithName(const string &id) {
        int nArgs = 0;
        string name = id;
        if (peekIsSymbol(".")) {
            expectSymbol(".");
            string sub = expectIdentifier();
            SymInfo* si = st.resolve(id);
            if (si) {
                writePushForSymbol(*si);
                name = si->type + "." + sub;
                nArgs = 1;
            } else {
                name = id + "." + sub;
            }
        } else {
            name = className + "." + id;
            vm.writePush("pointer", 0);
            nArgs = 1;
        }
        expectSymbol("(");
        nArgs += compileExpressionList();
        expectSymbol(")");
        vm.writeCall(name, nArgs);
    }

    int compileExpressionList() {
        if (peekIsSymbol(")")) return 0;
        int cnt = 0;
        compileExpression(); ++cnt;
        while (peekIsSymbol(",")) { expectSymbol(","); compileExpression(); ++cnt; }
        return cnt;
    }

    void writePushForSymbol(const SymInfo &si) {
        string seg;
        switch(si.kind) {
            case K_STATIC: seg = "static"; break;
            case K_FIELD:  seg = "this";   break;
            case K_ARG:    seg = "argument"; break;
            case K_VAR:    seg = "local";  break;
            default: throw runtime_error("Unknown kind");
        }
        vm.writePush(seg, si.index);
    }
    void writePopForSymbol(const SymInfo &si) {
        string seg;
        switch(si.kind) {
            case K_STATIC: seg = "static"; break;
            case K_FIELD:  seg = "this";   break;
            case K_ARG:    seg = "argument"; break;
            case K_VAR:    seg = "local";  break;
            default: throw runtime_error("Unknown kind");
        }
        vm.writePop(seg, si.index);
    }

    bool peekIsKeyword(const string &k) { return tk.type() == Tokenizer::T_KEYWORD && tk.token() == k; }
    bool peekIsSymbol(const string &s)  { return tk.type() == Tokenizer::T_SYMBOL && tk.token() == s; }

    void expectKeyword(const string &k) {
        if (!(tk.type() == Tokenizer::T_KEYWORD && tk.token() == k)) throw runtime_error("Expected keyword '" + k + "', got: " + tk.token());
        tk.advance();
    }
    void expectSymbol(const string &s) {
        if (!(tk.type() == Tokenizer::T_SYMBOL && tk.token() == s)) throw runtime_error("Expected symbol '" + s + "', got: " + tk.token());
        tk.advance();
    }
    string expectIdentifier() {
        if (tk.type() != Tokenizer::T_IDENTIFIER) throw runtime_error("Expected identifier, got: " + tk.token());
        string id = tk.token();
        tk.advance();
        return id;
    }
    string expectAnyTokenAsString() {
        if (tk.type() == Tokenizer::T_IDENTIFIER || tk.type() == Tokenizer::T_KEYWORD || tk.type() == Tokenizer::T_INT_CONST) {
            string s = tk.token(); tk.advance(); return s;
        }
        if (tk.type() == Tokenizer::T_SYMBOL) {
            string s = tk.token(); tk.advance(); return s;
        }
        throw runtime_error("Expected token, got: " + tk.token());
    }
};

vector<string> listJackFiles(const string &path) {
    vector<string> out;
    namespace fs = std::filesystem;
    fs::path p(path);
    if (fs::is_directory(p)) {
        for (auto &entry : fs::directory_iterator(p)) {
            if (entry.path().extension() == ".jack") out.push_back(entry.path().string());
        }
    } else {
        if (p.extension() == ".jack") out.push_back(path);
    }
    return out;
}

int main(int argc, char **argv) try {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <file.jack|directory>\n";
        return 1;
    }
    auto files = listJackFiles(argv[1]);
    if (files.empty()) {
        cerr << "No .jack files found.\n";
        return 1;
    }

    for (auto &f : files) {
        string outVm = filesystem::path(f).replace_extension(".vm").string();
        CompilationEngine ce(f);
        ce.compileToFile(outVm);
        cout << "Wrote " << outVm << "\n";
    }
    return 0;
} catch (const exception &e) {
    cerr << "Error: " << e.what() << "\n";
    return 2;
}

