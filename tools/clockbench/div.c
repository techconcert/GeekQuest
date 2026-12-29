unsigned __udivsi3(unsigned n,unsigned d);
static unsigned dm(unsigned n,unsigned d,unsigned*r){unsigned q=0,b=1;if(!d)return 0;while(d<n&&!(d>>31)){d<<=1;b<<=1;}while(b){if(n>=d){n-=d;q|=b;}d>>=1;b>>=1;}*r=n;return q;}
unsigned __udivsi3(unsigned n,unsigned d){unsigned r;return dm(n,d,&r);}
unsigned __umodsi3(unsigned n,unsigned d){unsigned r=0;dm(n,d,&r);return r;}
int __divsi3(int a,int b){unsigned r,q=dm(a<0?-a:a,b<0?-b:b,&r);return (a^b)<0?-(int)q:(int)q;}
int __modsi3(int a,int b){unsigned r=0;dm(a<0?-a:a,b<0?-b:b,&r);return a<0?-(int)r:(int)r;}
