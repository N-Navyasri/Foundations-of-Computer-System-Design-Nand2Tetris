#include <iostream>     
#include <fstream>     
#include <sstream>      
#include <string>       
#include <vector>
#include <set>
#include <map>         
#include <algorithm>    
#include <cctype>      
#include <filesystem>   
#include <sys/stat.h>
using namespace std;

int main(int argc,char * argv[]){
  string filename;
  cout<<"Enter file :";
   getline(cin,filename);
   ifstream infile(filename);
   if(!infile) {
   cerr << "Error opening file :" << filename << endl;
   return 1;
   }
   stringstream buffer;
   buffer << infile.rdbuf();
   string f=buffer.str();
  string out="";
  set<string> keyword = {"class","constructor","function","method","field","var", 
                            "int","char","boolean","void","true","false","null","this",
                            "let","do","if","else","while","return","static"};
  set<char> symbol = {'(',')','[',']','{','}','.',',',';','+','-','*','/','&','|','<','>','=','~'};
  int j=0;
  out+="<tokens>\n";
  while(j<f.length()){
      char c=f[j];
      if(c==' '){
         j++;
      }
      else if(c=='\n' || c=='\t'){
      j++;
      }
      else if (c == '/') {
            if (j + 1 < f.length()) {
                if (f[j + 1] == '/') {
                    int i = j + 2;
                    while (i < f.length() && f[i] != '\n') {
                        i++;
                    }
                    j = i + 1;
                } else if (f[j + 1] == '*') {
                    int i = j + 2;
                    while (i + 1 < f.length() && !(f[i] == '*' && f[i + 1] == '/')) {
                        i++;
                    }
                    j = i + 2;
                } else {
                    out += "  <symbol> / </symbol>\n";
                    j++;
                }
            } else {
                out+= "  <symbol> / </symbol>\n";
                j++;
            }
        }
      
      else if(symbol.count(c)){
        out+="  ";
        out+="<symbol> ";
        if(c=='<'){
          out+="&lt;";
        }
        else if(c=='>'){
          out+="&gt;";
        }
        else if(c=='&'){
          out+="&amp;";
        }
        else{
          out+=c;
        }
        out+=" </symbol>\n";
        j++;
      }
      else if(c=='"'){
        int i=j+1;
        out+="  ";
        out+="<stringConstant> ";
        while(i<f.length() && f[i]!='"'){
          out+=f[i];
          i++;
        }
        out+=" </stringConstant>\n";
        j=i+1;
      }
      else if(c>='0' && c<='9'){
        int i=j;
        out+="  ";
        out+="<integerConstant> ";
        while(i<f.length() && c>='0' && c<='9'){
          out+=c;
          i++;
          c=f[i];
        }
        out+=" </integerConstant>\n";
        j=i;
      }
      else if((c>='0' && c<='9') || (c>='a' && c<='z') ||(c>='A' && c<='Z') || c=='_'){
          int i=j;
          string out1="";
          while(i<f.length() && ((c>='0' && c<='9') || (c>='a' && c<='z') ||(c>='A' && c<='Z') || c=='_')){
            out1+=c;
            i++;
            c=f[i];
          }
          out+="  ";
          if(keyword.count(out1)){
            out+="<keyword> ";
            out+=out1;
            out+=" </keyword>\n";
          }else{
            out+="<identifier> ";
            out+=out1;
            out+=" </identifier>\n";
          }
          j=i;
      }
   }   
    
    out+="</tokens>\n";
    cout<<"Enter output file :";
    string ofile;
    cin>>ofile;
    ofstream outfile(ofile);
    outfile<<out;
    outfile.close();
  
}
