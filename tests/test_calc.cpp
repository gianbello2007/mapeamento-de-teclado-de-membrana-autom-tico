#include "calc.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
// mini tokenizer de teste: 1 char/str -> token
static std::vector<uint8_t> tk(const char* s){
  std::vector<uint8_t> v;
  struct M{const char*s; uint8_t t;} m[]={{"sin(",T_SIN},{"cos(",T_COS},{"tan(",T_TAN},{"asin(",T_ASIN},{"log(",T_LOG},{"ln(",T_LN},
   {"sqrt(",T_SQRT},{"cbrt(",T_CBRT},{"^(",T_POW},{"xr(",T_XROOT},{"Pol(",T_POL},{"Rec(",T_REC},{"Ans",T_ANS},{"pi",T_PI},
   {"nPr",T_NPR},{"nCr",T_NCR},{"sq",T_SQR},{"cu",T_CUBE},{"inv",T_INV},{"~",T_NEG},{"E",T_EXP},{"/",T_FRAC},{"o",T_DMS},
   {"+",T_ADD},{"-",T_SUB},{"*",T_MUL},{":",T_DIV},{"(",T_LPAR},{")",T_RPAR},{",",T_COMMA},{".",T_DOT},{"!",T_FACT},{"%",T_PCT},
   {"A",T_VA},{"F",T_VF},{"e",T_E},{"r",T_RADM}};
  while(*s){ if(*s>='0'&&*s<='9'){v.push_back(T_D0+*s-'0');s++;continue;}
    bool f=false; for(auto&x:m){size_t l=strlen(x.s); if(!strncmp(s,x.s,l)){v.push_back(x.t);s+=l;f=true;break;}}
    if(!f){printf("bad %s\n",s);return v;} }
  return v;
}
static std::string vis(const char* s){ std::string o; for(;*s;s++){unsigned char c=*s;
  if(c==0x8A)o+="E";else if(c==0x88)o+="_|";else if(c==0x85)o+="o";else o+=c;} return o;}
int fails=0;
void T(const char* e, double exp, CalcState& st, int expErr=0){
  auto v=tk(e); auto r=calcEval(v.data(),v.size(),st);
  bool ok = expErr? r.err==expErr : (r.err==0 && fabs(r.v-exp)<=1e-9*fmax(1,fabs(exp)));
  if(!ok){fails++;} printf("%s %-22s = %.12g err=%d pos=%d\n", ok?"ok  ":"FAIL", e, r.v, r.err, r.errPos);
  if(!r.err) st.ans=r.v;
}
void F(double v, CalcState&st, const char* want){char b[64]; fmtNumber(v,st,b,64); std::string s=vis(b);
  bool ok=s==want; if(!ok)fails++; printf("%s fmt %.15g -> %s (want %s)\n", ok?"ok  ":"FAIL", v, s.c_str(), want);}
int main(){
  CalcState st{}; st.angle=ANG_DEG; st.dmode=DM_NORM; st.dnum=1;
  T("2+3*4",14,st); T("(2+3)*4",20,st); T("2:3pi",2/(3*M_PI),st); T("~2sq",-4,st); T("2^(10)",1024,st);
  T("2^(3)^(2)",64,st); T("sin(30)",0.5,st); T("cos(90)",0,st); T("tan(90)",0,st,E_MATH); T("tan(45",1,st);
  T("asin(1)",90,st); T("log(1000)",3,st); T("ln(e)",1,st); T("sqrt(2)sq",2,st); T("sqrt(~4)",0,st,E_MATH);
  T("5!",120,st); T("10nCr3",120,st); T("10nPr3",720,st); T("1E3",1000,st); T("1.5E~3",0.0015,st);
  T("2/3+1/3",1,st); T("1/2/3",1+2.0/3,st); T("2o30o",2.5,st); T("12o30o36o",12.51,st); T("3xr(27)",3,st);
  T("3xr(~27)",-3,st); T("Ans+1",-2,st); T("1:0",0,st,E_MATH); T("2++",0,st,E_SYNTAX); T("(2+3",5,st);
  T("2+3)",0,st,E_SYNTAX); T("Pol(1,1)",sqrt(2),st); T("F",45,st); T("Rec(2,60)",1,st); T("2(3+4)",14,st);
  T("4inv",0.25,st); T("50%",0.5,st); T("cbrt(8)",2,st); T("pir",180,st); T("1..2",0,st,E_SYNTAX);
  T("10^(100)",0,st,E_MATH); T("69!",1.711224524e98,st); T("~8^(1:3)",-2,st); T("(~8)^(1:3)",-2,st);
  F(1234567890123.0,st,"1.23456789E12"); F(0.5,st,"0.5"); F(1.0/3,st,"0.3333333333"); F(0.001,st,"1E-3");
  F(-2.5e-7,st,"-2.5E-7"); F(100,st,"100"); F(9999999999,st,"9999999999"); F(sin(M_PI/6),st,"0.5");
  F(2.0/3*1000,st,"666.6666667");
  st.dmode=DM_FIX; st.dnum=2; F(3.14159,st,"3.14"); F(0,st,"0.00");
  st.dmode=DM_SCI; st.dnum=3; F(1234,st,"1.23E3");
  st.dmode=DM_NORM; st.dnum=2; F(0.001,st,"0.001");
  char b[64];
  fmtFraction(0.75,false,b,64); printf("frac %s\n",vis(b).c_str());
  fmtFraction(7.0/3,true,b,64); printf("frac mixed %s\n",vis(b).c_str());
  printf("frac pi ok=%d\n", fmtFraction(M_PI,false,b,64));
  fmtDMS(12.51,b,64); printf("dms %s\n",vis(b).c_str());
  fmtEng(1234,engNaturalExp(1234),b,64); printf("eng %s\n",vis(b).c_str());
  fmtEng(1234,0,b,64); printf("eng0 %s\n",vis(b).c_str());
  printf("FAILS=%d\n",fails); return fails;
}
