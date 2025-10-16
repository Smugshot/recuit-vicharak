#include <iostream>
#include <string>
#include <fstream>
#include <cctype>
#include <vector>
#include <map>


using namespace std;

enum class TokenType{
     KEYWORD_INT,
     KEYWORD_IF,
     IDENTIFIER,
     NUMBER,
     ASSIGN,
     PLUS,
     MINUS,
     IF,
     EQUAL,
     SEMICOLON, 
     UNKNOWN
};

struct Token
{
    TokenType type;
    string value;
};



class AstNode{
    public:
        virtual ~AstNode(){}
};



class VariableNode : public AstNode{
    public:
    string name ;
    VariableNode(const string& name): name(name){}
};

class NumberNode : public AstNode{
    public:
    string value ;
    NumberNode(const string& val): value(val){}
};

class VarDeclNode : public AstNode{
    public:
    VariableNode* varNode;
    VarDeclNode(VariableNode* varNode) : varNode(varNode){}
};
class AssignmentNode : public AstNode{
    public:
    VariableNode* varNode;
    AstNode* expression;
    AssignmentNode(VariableNode* var , AstNode* expr) : varNode(var) , expression(expr){}
};

class Parser{
    public:
        vector<Token> tokens;
        size_t current = 0;

        Parser(const vector<Token>& tokens) : tokens(tokens){}

        Token peek(){
            return tokens[current];
        }

        Token advance(){
            if (current < tokens.size())
            {
                return tokens[current++];
            }
            return tokens.back();
        }



        vector<AstNode*> parse(){
            vector<AstNode*> statments;
            while(current < tokens.size() && peek().type != TokenType::UNKNOWN){
                AstNode* stmt = parse_statment();
                if(stmt != nullptr){
                    statments.push_back(stmt);
                }
            }
            return statments;
        }


        AstNode* parse_statment(){
            if(peek().type == TokenType::KEYWORD_INT){
                return parse_var_decl();                
            }else if(peek().type == TokenType::IDENTIFIER){
                return parse_assignment();
            }else{
                advance();
                return nullptr;
            }
        }


        AstNode* parse_var_decl(){
            if(peek().type == TokenType::KEYWORD_INT){
                advance();

                if (peek().type == TokenType::IDENTIFIER)
                {
                    Token name_token = advance();
                    
                    if(peek().type == TokenType::SEMICOLON){
                        advance();
                        VariableNode*  varNode = new VariableNode (name_token.value);
                        return new VarDeclNode(varNode);
                    }else{
                        cerr<< "Parser Error : Didnt got the ';' after the variable "<<endl;
                        return nullptr;
                    }
                }else{
                    cerr<< "Parser Error : Didnt got the variable name after 'int'. "<<endl;
                    return nullptr;
                    
                }
                
            }
            return nullptr;
        }


        AstNode* parse_assignment(){
            Token name_token = advance();
            if (peek().type == TokenType::ASSIGN)
            {
                advance();
                AstNode* expr = parse_expression();

                if(expr != nullptr){
                    if (peek().type == TokenType::SEMICOLON)
                    {
                        advance();
                        VariableNode* varNode = new VariableNode(name_token.value);
                        return new AssignmentNode(varNode , expr) ;
                    }else{
                        cerr<<" PARSER error: there should be ';' after every expression there is missing semiclon"<<endl;
                        return nullptr;
                    }
                }else{
                    return nullptr;
                }
            }else{
                cerr<<"Parser Error : therer must be '=' ssign for an assignment "<< endl;
                return nullptr;
            }
            
        }


        AstNode* parse_expression(){
            if(peek().type == TokenType::NUMBER){
                Token num_token = advance();
                return new NumberNode(num_token.value);
            }else{
                cerr<<"Parser error : i want a number for expression."<<endl;
                return nullptr;
            }
        }


};

class CodeGenerator{
    public:
        map<string , int> symbol_table;
        int next_mem_addr = 200;

        void generate(const vector<AstNode*>& ast){
            cout<<".text"<<endl;
            for(const auto& node : ast){
                generate_for_node(node);
            }
            cout << "hlt"<<endl;
        }

        void generate_for_node(AstNode* node){
            if(auto* decl = dynamic_cast<VarDeclNode*>(node)){
                string var_name = decl->varNode->name;
                if(symbol_table.find(var_name)==symbol_table.end()){
                    symbol_table[var_name] = next_mem_addr++;
                }
            }else if(auto* assign = dynamic_cast<AssignmentNode*>(node)){
                if (auto* num = dynamic_cast<NumberNode*>(assign->expression))
                {
                    cout<<"ldi A, "<<num->value<<endl;
                    cout<<"sta, "<<symbol_table[assign->varNode->name]<<endl;

                }
                
            }
        }
    
};


int main(){
    //adress first 
    ifstream sourceFile("../simpleText.txt");

    if(!sourceFile.is_open()){
        cout<<"error in file opening!!"<<endl;

    }else{
        cout<<"Opening file  succesfully"<<endl;
    }
    vector<Token> tokens;
    char c;

    while(sourceFile.get(c)){
        if (isspace(c))
        {
            continue;
        }

        if(c ==';' ){
            cout<< "Congrats!! SEMICOLON TOKEN FOUND:"<<c<< endl;
            tokens.push_back({TokenType::SEMICOLON, ";"});

        }else if (c =='=')
        {
            tokens.push_back({TokenType::ASSIGN, "="});
        }else if(isdigit(c)){
            string NumberWord;
            NumberWord = NumberWord+c;

            while (isdigit(sourceFile.peek()))
            {
                sourceFile.get(c);
                NumberWord = NumberWord+c;
            }
            
            cout<<"Congrats NUMBER TOKEN FOUND:"<< NumberWord<<endl;
            tokens.push_back({TokenType::NUMBER,NumberWord});

        }else if(isalpha(c)){
            string AlphaWord;
            AlphaWord = AlphaWord+c;
             while (isalpha(sourceFile.peek()))
            {
                sourceFile.get(c);
                AlphaWord = AlphaWord+c;
            }
            
            if(AlphaWord == "int"){
    
                cout<<"Congrats KEYWORD_INT TOKEN FOUND:"<<AlphaWord<<endl;
                tokens.push_back({TokenType::KEYWORD_INT,AlphaWord});
            }else if(AlphaWord == "if"){
                cout<<"Congrats KEYWORD_IF TOKEN FOUND:"<<AlphaWord<<endl;
                tokens.push_back({TokenType::KEYWORD_IF,AlphaWord});
                
            }else{
                cout<<"CONGRATS ALPHABET TOKEN FOUND:"<<AlphaWord<<endl;
                tokens.push_back({TokenType::IDENTIFIER,AlphaWord});
            }
        }else{
            tokens.push_back({TokenType::UNKNOWN , string(1 , c)});
        }


        
        
    }
    
    if(!tokens.empty()){
        Parser parser(tokens);
        vector<AstNode*> ast = parser.parse();
        if (!ast.empty())
        {
            CodeGenerator generator;
            generator.generate(ast);
        }
        
    }


   

return 0;
    
}