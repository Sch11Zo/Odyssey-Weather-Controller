/* OWC 0.13: isolated H6 lane 0 pair test. */
#include "winmini.h"
int _fltused = 0;
typedef unsigned char B; typedef unsigned int U32;
#define BAD ((HANDLE)(-1LL))
#define RVA 0x016DD948u
static const B expected[20]={0xf3,0x0f,0x11,0x41,0x40,0x48,0x8b,0xcb,0xe8,0x9b,0x2a,0x04,0,0x48,0x8b,0x83,0x60,0x02,0,0};
/* Offsets are fixed to match emitted assembly. */
typedef struct { volatile U64 last, target; volatile U32 hits, changes, natural, force, bits, overrides; } Telemetry;
static Telemetry t, w, cl, fog;
#define CAP 32768u
/* Each record is immutable after the nonzero address is published last. */
typedef struct { U64 address, parent, lo, hi; } FogRecord;
_Static_assert(sizeof(FogRecord)==32,"record layout");
static FogRecord records[CAP];
static volatile U32 captureCount;
static U64 fogPair[4]; /* address, parent, address, parent */
static volatile U32 fogRejected;
static WCHAR fogpath[1024];
static char csvbuf[8192];
_Static_assert(__builtin_offsetof(Telemetry,last)==0 && __builtin_offsetof(Telemetry,target)==8 && __builtin_offsetof(Telemetry,hits)==16 && __builtin_offsetof(Telemetry,changes)==20 && __builtin_offsetof(Telemetry,natural)==24 && __builtin_offsetof(Telemetry,force)==28 && __builtin_offsetof(Telemetry,bits)==32 && __builtin_offsetof(Telemetry,overrides)==36,"layout");
static HMODULE self; static HANDLE proc; static U64 base; static WCHAR logpath[1024],statuspath[1024];
static char* str(char*p,const char*s){while(*s)*p++=*s++;return p;}
static char* hex(char*p,U64 v,int n){const char*d="0123456789ABCDEF";while(n--)*p++=d[(v>>(n*4))&15];return p;}
static char* num(char*p,U64 v){char b[24];int n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*p++=b[--n];return p;}
static void write_text(const WCHAR*p,const char*s,int append){DWORD n=0,l=0;while(s[l])l++;HANDLE h=CreateFileW(p,append?4:0x40000000,7,0,append?4:2,0x80,0);if(h!=BAD){WriteFile(h,s,l,&n,0);CloseHandle(h);}}
static void log(const char*s){write_text(logpath,s,1);}
static int readmem(U64 a,void*p,SIZE_T n){SIZE_T got=0;return ReadProcessMemory(proc,(void*)a,p,n,&got)&&got==n;}
static void path(WCHAR*d,const WCHAR*name){DWORD n=GetModuleFileNameW(self,d,1024);if(!n||n>=950){d[0]=0;return;}while(n&&d[n-1]!='\\'&&d[n-1]!='/')n--;while(*name)d[n++]=*name++;d[n]=0;}
static U32 u32(B*p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static int match(void){B b[20];if(!readmem(base+RVA,b,20))return 0;for(int i=0;i<20;i++)if(b[i]!=expected[i])return 0;return 1;}
static int build_match(void){B b[128];if(!readmem(base,b,64)||b[0]!='M'||b[1]!='Z')return 0;U32 o=u32(b+60);if(o>0x100000||!readmem(base+o,b,128))return 0;return u32(b)==0x4550&&b[4]==0x64&&b[5]==0x86&&u32(b+8)==0x6198213B&&u32(b+80)==0x11BDF000;}
static void emit(B**p,const B*b,int n){for(int i=0;i<n;i++)*(*p)++=b[i];}
static void e64(B**p,U64 v){for(int i=0;i<8;i++)*(*p)++=(B)(v>>(8*i));}
/* The first 8 bytes are two complete, position-independent instructions.
   Replay the store, preserve flags and scratch GPRs, collect candidate,
   optionally change only the scalar just stored, then replay mov rcx,rbx.
   Original call at RVA+8 stays at its original address. */
static unsigned stub(B*out,U64 back){B*p=out;emit(&p,expected,5);
  const B a[]={0x9c,0x50,0x52,0x48,0xba};emit(&p,a,sizeof(a));e64(&p,(U64)&t);
  const B b[]={0x48,0x8d,0x41,0x40, /* lea rax,[rcx+40] */
  0x48,0x87,0x02, /* xchg [rdx],rax */
  0x48,0x83,0xe8,0x40, /* sub rax,40 */
  0x48,0x39,0xc8, /* cmp rax,rcx */
  0x74,0x04,0xf0,0xff,0x42,0x14, /* increment changes if new */
  0x66,0x0f,0x7e,0xc0, /* movd eax,xmm0 */
  0x89,0x42,0x18, /* observed natural bits */
  0xf0,0xff,0x42,0x10, /* increment hits */
  0x83,0x7a,0x1c,0x00,0x74};emit(&p,b,sizeof(b));B*j1=p++;
  const B c[]={0x48,0x8d,0x41,0x40,0x48,0x3b,0x42,0x08,0x75};emit(&p,c,sizeof(c));B*j2=p++;
  const B d[]={0x8b,0x42,0x20,0x89,0x41,0x40,0xf0,0xff,0x42,0x24};emit(&p,d,sizeof(d));*j1=(B)(p-j1-1);*j2=(B)(p-j2-1);
  /* H1/H2 write RCX+10 before the common H5 path. Observe its current
     value here; independent override, only at the captured stable address.
     All scratch registers and flags are already saved. */
  const B ca[]={0x48,0xba};emit(&p,ca,sizeof(ca));e64(&p,(U64)&cl);
  const B cb[]={0x48,0x8d,0x41,0x10,0x48,0x87,0x02,
     0x48,0x83,0xe8,0x10,0x48,0x39,0xc8,0x74,0x04,0xf0,0xff,0x42,0x14,
     0x8b,0x41,0x10,0x89,0x42,0x18,0xf0,0xff,0x42,0x10,
     0x83,0x7a,0x1c,0,0x74};emit(&p,cb,sizeof(cb));B*cj1=p++;
  const B cd[]={0x48,0x8d,0x41,0x10,0x48,0x3b,0x42,0x08,0x75};emit(&p,cd,sizeof(cd));B*cj2=p++;
  const B cf[]={0x8b,0x42,0x20,0x89,0x41,0x10,0xf0,0xff,0x42,0x24};emit(&p,cf,sizeof(cf));*cj1=(B)(p-cj1-1);*cj2=(B)(p-cj2-1);
  const B e[]={0x5a,0x58,0x9d,0x48,0x8b,0xcb,0xff,0x25,0,0,0,0};emit(&p,e,sizeof(e));e64(&p,back);return (unsigned)(p-out);}
/* Try 64KiB-aligned addresses near the hook. No RWX allocation. */
static B* alloc_near(U64 site){U64 origin=site&~0xffffULL;for(U64 step=0x10000;step<=0x70000000;step+=0x10000){U64 choices[2]={origin+step,origin>step?origin-step:0};for(int j=0;j<2;j++){if(choices[j]<0x10000)continue;B*p=VirtualAlloc((void*)choices[j],4096,0x3000,4);if(p)return p;}}return 0;}
static int install(void){U64 site=base+RVA;if(!build_match()||!match()||(site&7)){log("ABORT_BUILD_OR_SIGNATURE\r\n");return 0;}B*p=alloc_near(site);if(!p){log("ABORT_ALLOC\r\n");return 0;}long long rel=(long long)(U64)p-(long long)(site+5);if(rel<-2147483648LL||rel>2147483647LL){log("ABORT_RANGE\r\n");return 0;}unsigned n=stub(p,site+8);DWORD old,ignored;if(!VirtualProtect(p,4096,0x20,&old)||!FlushInstructionCache(proc,p,n)){log("ABORT_RELAY_PROTECT\r\n");return 0;}if(!match()||!VirtualProtect((void*)site,8,0x40,&old)){log("ABORT_SITE_PROTECT\r\n");return 0;}U64 before=0,after=0x90909000000000e9ULL|((U64)(U32)rel<<8);for(int i=0;i<8;i++)before|=(U64)expected[i]<<(8*i);int ok=__atomic_compare_exchange_n((U64*)site,&before,after,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);int flush=FlushInstructionCache(proc,(void*)site,8);int restore=VirtualProtect((void*)site,8,old,&ignored);if(!ok){log("ABORT_SITE_CHANGED\r\n");return 0;}if(!flush||!restore)log("WARNING_CACHE_OR_PROTECTION\r\n");log("H5_INSTALLED_PASSIVE; original CALL unchanged.\r\n");return 1;}
/* H4: movss [rdx+30h],xmm3. Only the first complete 5-byte
   instruction is replaced. Preserve the next instruction and the preceding
   two bytes using an aligned 8-byte compare/exchange. */
#define WIND_RVA 0x10133F82u
static const B wind_expected[17]={0xf3,0x0f,0x11,0x5a,0x30,0x48,0x8b,0x81,0x60,0x02,0,0,0xf3,0x0f,0x10,0x40,0x30};
static int wind_match(void){B b[17];if(!readmem(base+WIND_RVA,b,17))return 0;for(int i=0;i<17;i++)if(b[i]!=wind_expected[i])return 0;return 1;}
static unsigned wind_stub(B*out,U64 back){B*p=out;emit(&p,wind_expected,5);
  const B a[]={0x9c,0x50,0x41,0x53,0x49,0xbb};emit(&p,a,sizeof(a));e64(&p,(U64)&w);
  const B b[]={0x48,0x8d,0x42,0x30, /* lea rax,[rdx+30] */
  0x49,0x87,0x03, /* xchg [r11],rax */
  0x48,0x83,0xe8,0x30,0x48,0x39,0xd0, /* compare previous base */
  0x74,0x05,0xf0,0x41,0xff,0x43,0x14,
  0x66,0x0f,0x7e,0xd8, /* movd eax,xmm3 */
  0x41,0x89,0x43,0x18,0xf0,0x41,0xff,0x43,0x10,
  0x41,0x83,0x7b,0x1c,0,0x74};emit(&p,b,sizeof(b));B*j1=p++;
  const B c[]={0x48,0x8d,0x42,0x30,0x49,0x3b,0x43,0x08,0x75};emit(&p,c,sizeof(c));B*j2=p++;
  const B d[]={0x41,0x8b,0x43,0x20,0x89,0x42,0x30,0xf0,0x41,0xff,0x43,0x24};emit(&p,d,sizeof(d));*j1=(B)(p-j1-1);*j2=(B)(p-j2-1);
  const B e[]={0x41,0x5b,0x58,0x9d,0xff,0x25,0,0,0,0};emit(&p,e,sizeof(e));e64(&p,back);return (unsigned)(p-out);}
static int install_wind(void){U64 site=base+WIND_RVA,aligned=site-2;if(!build_match()||!wind_match()||(aligned&7)){log("H4_ABORT_BUILD_OR_SIGNATURE\r\n");return 0;}B*p=alloc_near(site);if(!p){log("H4_ABORT_ALLOC\r\n");return 0;}long long rel=(long long)(U64)p-(long long)(site+5);if(rel<-2147483648LL||rel>2147483647LL)return 0;unsigned n=wind_stub(p,site+5);DWORD old,ignored;if(!VirtualProtect(p,4096,0x20,&old)||!FlushInstructionCache(proc,p,n))return 0;
  U64 before=0;if(!wind_match()||!readmem(aligned,&before,8))return 0;for(int i=0;i<5;i++)if(((before>>(8*(i+2)))&255)!=wind_expected[i])return 0;
  U64 after=(before&0xff0000000000ffffULL)|0xe90000ULL|((U64)(U32)rel<<24);
  if(!VirtualProtect((void*)aligned,8,0x40,&old))return 0;
  int ok=__atomic_compare_exchange_n((U64*)aligned,&before,after,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);int flush=FlushInstructionCache(proc,(void*)aligned,8);int restore=VirtualProtect((void*)aligned,8,old,&ignored);if(!ok){log("H4_ABORT_SITE_CHANGED\r\n");return 0;}if(!flush||!restore)log("H4_WARNING_CACHE_OR_PROTECTION\r\n");log("H4_INSTALLED_PASSIVE\r\n");return 1;}
/* Candidate source sites, both left untouched. */
static int cloud_match(void){
  const B a[]={0xf3,0x0f,0x11,0x49,0x10,0xf3,0x0f,0x10,0x41,0x48,0xf3,0x0f,0x5c,0x41,0x4c};
  const B b[]={0xf3,0x0f,0x11,0x41,0x10,0x8b,0x41,0x4c,0x89,0x41,0x44,0x8b,0x41,0x3c};B q[15];
  if(!readmem(base+0x016DD8C9u,q,sizeof(a)))return 0;for(int i=0;i<sizeof(a);i++)if(q[i]!=a[i])return 0;
  if(!readmem(base+0x016DD90Eu,q,sizeof(b)))return 0;for(int i=0;i<sizeof(b);i++)if(q[i]!=b[i])return 0;
  return 1;
}

#define FOG_RVA 0x0C5D7AA8u
static const B fog_expected[]={0x0f,0x14,0xe1,0x0f,0x14,0xe3,0x0f,0x11,0xa0,0x80,0,0,0,0x48,0x8b,0x47,0x40,0x0f,0x11,0x80,0x60,0x01,0,0};
static int fog_match(void){B b[sizeof(fog_expected)];if(!readmem(base+FOG_RVA,b,sizeof(b)))return 0;for(unsigned i=0;i<sizeof(b);i++)if(b[i]!=fog_expected[i])return 0;return 1;}
static unsigned fog_stub(B*out,U64 back){B*p=out;
  emit(&p,fog_expected,13); /* original instructions, unmodified */
  const B a[]={0x9c,0x50,0x52,0x41,0x53,0x4c,0x8d,0x98,0x80,0,0,0,0x48,0xba};emit(&p,a,sizeof(a));e64(&p,(U64)&fog);
  const B b[]={0x4c,0x89,0xd8,0x48,0x87,0x02,0x4c,0x39,0xd8,0x74,0x04,0xf0,0xff,0x42,0x14,
    0x41,0x8b,0x03,0x89,0x42,0x18,0xf0,0xff,0x42,0x10};emit(&p,b,sizeof(b));
  /* Reserve a unique slot with lock xadd. Write payload then publish address.
     No game-memory writes except the replayed original store. */
  const B count[]={0x48,0xba};emit(&p,count,sizeof(count));e64(&p,(U64)&captureCount);
  const B reserve[]={0xb8,1,0,0,0,0xf0,0x0f,0xc1,0x02,0x3d,0,0x80,0,0,0x73};emit(&p,reserve,sizeof(reserve));B*j=p++;
  const B slot[]={0x48,0xc1,0xe0,5,0x48,0xba};emit(&p,slot,sizeof(slot));e64(&p,(U64)&records[0]);
  const B payload[]={0x48,0x01,0xc2,0x48,0x89,0x7a,8,0x49,0x8b,0x03,0x48,0x89,0x42,0x10,0x49,0x8b,0x43,8,0x48,0x89,0x42,0x18,0x4c,0x89,0x1a};emit(&p,payload,sizeof(payload));*j=(B)(p-j-1);
  /* Only lane 0, only a learned address+parent pair, with both invariant
     lanes and plausible natural density checked on every invocation. */
  const B f[]={0x48,0xba};emit(&p,f,sizeof(f));e64(&p,(U64)&fog);
  const B f0[]={0x83,0x7a,0x1c,0,0x0f,0x84};emit(&p,f0,sizeof(f0));B*off=p;p+=4;
  const B f1[]={0x48,0xb8};emit(&p,f1,sizeof(f1));e64(&p,(U64)&fogPair);
  const B f2[]={0x4c,0x3b,0x18,0x75,0x06,0x48,0x3b,0x78,0x08,0x74,0x0c,
     0x4c,0x3b,0x58,0x10,0x75,0x00,0x48,0x3b,0x78,0x18,0x75,0x00};
  /* Branches to reject are filled below; first pair skips second pair. */
  B*paircode=p;emit(&p,f2,sizeof(f2));
  const B g1[]={0x41,0x81,0x7b,4,0,0,0x80,0x43,0x75};emit(&p,g1,sizeof(g1));B*g1j=p++;
  const B g2[]={0x41,0x81,0x7b,12,0,0xe0,0x2b,0x46,0x75};emit(&p,g2,sizeof(g2));B*g2j=p++;
  const B g3[]={0x41,0x81,0x3b,0x0a,0xd7,0x23,0x3c,0x77};emit(&p,g3,sizeof(g3));B*g3j=p++; /* natural <= .01, unsigned rejects negative/NaN */
  const B wr[]={0x8b,0x42,0x20,0x41,0x89,0x03,0xf0,0xff,0x42,0x24,0xeb};emit(&p,wr,sizeof(wr));B*done=p++;
  B*reject=p;const B rj[]={0xc7,0x42,0x1c,0,0,0,0,0x48,0xb8};emit(&p,rj,sizeof(rj));e64(&p,(U64)&fogRejected);const B ri[]={0xf0,0xff,0x00};emit(&p,ri,sizeof(ri));
  /* Fill rejection branches for the second candidate. */
  paircode[16]=(B)(reject-(paircode+17));paircode[22]=(B)(reject-(paircode+23));
  *g1j=(B)(reject-g1j-1);*g2j=(B)(reject-g2j-1);*g3j=(B)(reject-g3j-1);*done=(B)(p-done-1);
  U32 delta=(U32)(p-off-4);for(int i=0;i<4;i++)off[i]=(B)(delta>>(8*i));
  const B e[]={0x41,0x5b,0x5a,0x58,0x9d,0xff,0x25,0,0,0,0};emit(&p,e,sizeof(e));e64(&p,back);return (unsigned)(p-out);}
static int csv_flush(HANDLE h,char **p){DWORD n=0,len=(DWORD)(*p-csvbuf);if(len&&!WriteFile(h,csvbuf,len,&n,0))return 0;if(n!=len)return 0;*p=csvbuf;return 1;}
static void dump_fog(void){U32 limit=__atomic_load_n(&captureCount,__ATOMIC_ACQUIRE);if(limit>CAP)limit=CAP;
  HANDLE h=CreateFileW(fogpath,0x40000000,7,0,2,0x80,0);if(h==BAD){log("FOG_CAPTURE_FILE_OPEN_FAILED\r\n");return;}
  char *p=csvbuf;U32 count=0;int ok=1;p=str(p,"Index,Address,ParentRDI,Lane0Bits,Lane1Bits,Lane2Bits,Lane3Bits\r\n");
  for(U32 i=0;i<limit;i++){FogRecord *r=&records[i];U64 a=__atomic_load_n(&r->address,__ATOMIC_ACQUIRE);if(!a)continue;
    p=num(p,i);*p++=',';p=hex(p,a,16);*p++=',';p=hex(p,r->parent,16);*p++=',';p=hex(p,(U32)r->lo,8);*p++=',';p=hex(p,r->lo>>32,8);*p++=',';p=hex(p,(U32)r->hi,8);*p++=',';p=hex(p,r->hi>>32,8);p=str(p,"\r\n");count++;
    if(p-csvbuf>8000&&!csv_flush(h,&p)){ok=0;break;}}
  if(ok)ok=csv_flush(h,&p);CloseHandle(h);char msg[128],*q=msg;q=str(q,ok?"FOG_CAPTURE_SAVED_RECORDS=":"FOG_CAPTURE_WRITE_FAILED_RECORDS=");q=num(q,count);q=str(q,"\r\n");*q=0;log(msg);
}
static int install_fog(void){U64 site=base+FOG_RVA;if(!build_match()||!fog_match()||(site&7)){log("H6_ABORT_BUILD_OR_SIGNATURE\r\n");return 0;}
  B*p=alloc_near(site);if(!p){log("H6_ABORT_ALLOC\r\n");return 0;}long long rel=(long long)(U64)p-(long long)(site+5);if(rel<-2147483648LL||rel>2147483647LL)return 0;
  unsigned n=fog_stub(p,site+13);DWORD old,ignored;if(!VirtualProtect(p,4096,0x20,&old)||!FlushInstructionCache(proc,p,n))return 0;
  U64 before=0;for(int i=0;i<8;i++)before|=(U64)fog_expected[i]<<(8*i);
  U64 after=(before&0xffff000000000000ULL)|0x9000000000e9ULL|((U64)(U32)rel<<8);
  if(!fog_match()||!VirtualProtect((void*)site,8,0x40,&old))return 0;
  int ok=__atomic_compare_exchange_n((U64*)site,&before,after,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);int flush=FlushInstructionCache(proc,(void*)site,8);int restore=VirtualProtect((void*)site,8,old,&ignored);
  if(!ok){log("H6_ABORT_SITE_CHANGED\r\n");return 0;}if(!flush||!restore)log("H6_WARNING_CACHE_OR_PROTECTION\r\n");log("H6_INSTALLED_PASSIVE\r\n");return 1;}
static int fog_record_valid(FogRecord *r){return (U32)(r->lo>>32)==0x43800000u && (U32)(r->hi>>32)==0x462be000u && (U32)r->lo<=0x3c23d70au;}
static int learn_pair(void){
  if(captureCount<256)return 0;
  U64 a=__atomic_load_n(&records[0].address,__ATOMIC_ACQUIRE),b=__atomic_load_n(&records[1].address,__ATOMIC_ACQUIRE);
  if(!a||!b||a==b||records[0].parent==records[1].parent)return 0;
  for(U32 i=0;i<256;i++){FogRecord *r=&records[i];U64 addr=__atomic_load_n(&r->address,__ATOMIC_ACQUIRE);FogRecord *ref=&records[i&1];if(addr!=(i&1?b:a)||r->parent!=ref->parent||!fog_record_valid(r))return 0;
    if((i&1)&&(r->lo!=records[i-1].lo||r->hi!=records[i-1].hi))return 0;}
  fogPair[0]=a;fogPair[1]=records[0].parent;fogPair[2]=b;fogPair[3]=records[1].parent;return 1;
}
static int check_pair(U32 *cursor){U32 n=captureCount;if(n>CAP)n=CAP;while(*cursor<n){FogRecord*r=&records[*cursor];U64 a=__atomic_load_n(&r->address,__ATOMIC_ACQUIRE);if(!a)break;if(!fog_record_valid(r)||!((a==fogPair[0]&&r->parent==fogPair[1])||(a==fogPair[2]&&r->parent==fogPair[3])))return 0;(*cursor)++;}return 1;}
static int fogInstalled=0,fogStable=0,fogLevel=0;

static int cloudLevel=0,cloudInstalled=0,cloudStable=0;
static int rainPercent=0;
static int rainLevel=0,windLevel=0,windInstalled=0,windStable=0;

static WCHAR commandpath[1024];
static U64 sessionId,commandSeen,commandDone;
static const char *commandResult="NONE";
static int panelAuto=0;
static U32 transitionMs=15000,cycleMs=30000;
static int read_command(U64 *out){
 char b[256];DWORD n=0;HANDLE h=CreateFileW(commandpath,0x80000000,7,0,3,0x80,0);if(h==BAD)return 0;
 int ok=ReadFile(h,b,255,&n,0);CloseHandle(h);if(!ok||!n||n>=255)return 0;b[n]=0;
 char *q=b;for(int i=0;i<8;i++){U64 v=0;int digits=0;while(*q>='0'&&*q<='9'){if(++digits>19)return 0;v=v*10+(*q++-'0');}if(!digits)return 0;out[i]=v;if(i<7&&*q++!=' ')return 0;}
 return (*q=='\n'||*q=='\r'||!*q)&&out[0]==sessionId&&out[1]>commandSeen&&out[2]>=1&&out[2]<=4&&out[3]<=100&&out[4]<=100&&out[5]<=100&&out[6]>=5&&out[6]<=120&&out[7]>=20&&out[7]<=1800&&out[6]<=out[7];
}
static U32 floatbits(float f){union {float f;U32 u;} v;v.f=f;return v.u;}
static void report(const char*state,int installed,int stable){char b[2048],*p=b;p=str(p,"State=");p=str(p,state);p=str(p,"\nHooksInstalled=");p=num(p,installed);p=str(p,"\nReady=");p=num(p,stable);p=str(p,"\nEnabled=");p=num(p,t.force);p=str(p,"\nHits=");p=num(p,t.hits);p=str(p,"\nAddressChanges=");p=num(p,t.changes);p=str(p,"\nLastAddress=0x");p=hex(p,t.last,16);p=str(p,"\nNaturalBits=0x");p=hex(p,t.natural,8);p=str(p,"\nOverrideHits=");p=num(p,t.overrides);p=str(p,"\nRainLevelPercent=");p=num(p,rainPercent);p=str(p,"\nRequestedBits=0x");p=hex(p,t.bits,8);p=str(p,"\n");p=str(p,"WindInstalled=");p=num(p,windInstalled);p=str(p,"\nWindReady=");p=num(p,windStable);p=str(p,"\nWindEnabled=");p=num(p,w.force);p=str(p,"\nWindHits=");p=num(p,w.hits);p=str(p,"\nWindAddressChanges=");p=num(p,w.changes);p=str(p,"\nWindLastAddress=0x");p=hex(p,w.last,16);p=str(p,"\nWindNaturalBits=0x");p=hex(p,w.natural,8);p=str(p,"\nWindOverrideHits=");p=num(p,w.overrides);p=str(p,"\nWindLevelPercent=");p=num(p,windLevel);p=str(p,"\nWindRequestedBits=0x");p=hex(p,w.bits,8);p=str(p,"\n");p=str(p,"CloudInstalled=");p=num(p,cloudInstalled);p=str(p,"\nBlendReady=");p=num(p,cloudStable);p=str(p,"\nBlendEnabled=");p=num(p,cl.force);p=str(p,"\nBlendHits=");p=num(p,cl.hits);p=str(p,"\nBlendAddressChanges=");p=num(p,cl.changes);p=str(p,"\nBlendLastAddress=0x");p=hex(p,cl.last,16);p=str(p,"\nBlendNaturalBits=0x");p=hex(p,cl.natural,8);p=str(p,"\nBlendOverrideHits=");p=num(p,cl.overrides);p=str(p,"\nBlendLevelPercent=");p=num(p,cloudLevel);p=str(p,"\nBlendRequestedBits=0x");p=hex(p,cl.bits,8);p=str(p,"\n");p=str(p,"FogInstalled=");p=num(p,fogInstalled);p=str(p,"\nFogReady=");p=num(p,fogStable);p=str(p,"\nFogEnabled=");p=num(p,fog.force);p=str(p,"\nFogHits=");p=num(p,fog.hits);p=str(p,"\nFogAddressChanges=");p=num(p,fog.changes);p=str(p,"\nFogLastAddress=0x");p=hex(p,fog.last,16);p=str(p,"\nFogNaturalBits=0x");p=hex(p,fog.natural,8);p=str(p,"\nFogOverrideHits=");p=num(p,fog.overrides);p=str(p,"\nFogLevelPercent=");p=num(p,fogLevel);p=str(p,"\nFogRequestedBits=0x");p=hex(p,fog.bits,8);p=str(p,"\nFogRejected=");p=num(p,fogRejected);p=str(p,"\nFogPairA=0x");p=hex(p,fogPair[0],16);p=str(p,"\nFogPairB=0x");p=hex(p,fogPair[2],16);p=str(p,"\nFogCaptureReserved=");p=num(p,captureCount>CAP?CAP:captureCount);p=str(p,"\n");p=str(p,"Session=");p=num(p,sessionId);p=str(p,"\nCommandDone=");p=num(p,commandDone);p=str(p,"\nCommandResult=");p=str(p,commandResult);p=str(p,"\nAutomatic=");p=num(p,panelAuto);p=str(p,"\nTransitionSeconds=");p=num(p,transitionMs/1000);p=str(p,"\nCycleSeconds=");p=num(p,cycleMs/1000);p=str(p,"\n");*p=0;write_text(statuspath,b,0);write_text(logpath,b,1);}
static int foreground(void){DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);return pid==GetCurrentProcessId();}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static int valid_bits(U32 b){return b<=0x3f800000u||b==0x80000000u;}
static void stop(void){t.force=0;}
/* Interpolate only the requested scalar; retain all existing hook guards. */
typedef struct { U32 start,end; U64 elapsed; int active; U32 duration; } Ramp;
static Ramp ramps[4];
static U32 interpolate(U32 a,U32 b,float x){union {U32 u;float f;} v={a},w={b},out;float k=x*x*(3.0f-2.0f*x);out.f=v.f+(w.f-v.f)*k;return out.u;}
static void ramp_begin(int i,Telemetry *v,U32 goal){Ramp *r=&ramps[i];U32 start=v->force?v->bits:v->natural;if(start>(i==3?0x3ca3d70au:0x3f800000u))start=0;r->start=start;r->end=goal;r->elapsed=0;r->duration=transitionMs;r->active=1;v->bits=start;}
static void ramp_tick(int i,Telemetry *v,int suspended,U64 dt){Ramp*r=&ramps[i];if(!r->active)return;if(suspended)return;if(!v->force){r->active=0;return;}r->elapsed+=dt;if(r->elapsed>=r->duration){v->bits=r->end;r->active=0;log("TRANSITION_COMPLETE\r\n");}else v->bits=interpolate(r->start,r->end,(float)r->elapsed/(float)r->duration);}
static DWORD WINAPI run(void*unused){(void)unused;HMODULE pin;if(!GetModuleHandleExW(5,(const WCHAR*)self,&pin))return 0;proc=GetCurrentProcess();base=(U64)GetModuleHandleW(L"ACOdyssey.exe");path(logpath,L"OdysseyWeather.log");path(statuspath,L"OdysseyWeather.status");path(fogpath,L"OdysseyFogCapture.csv");path(commandpath,L"OdysseyWeather.command");sessionId=(GetTickCount64()<<20)^GetCurrentProcessId();write_text(logpath,"OWC 0.20 persistent panel / extended cycle. CTRL+F5 toggle automatic. CTRL+F2 dry, CTRL+F3 light rain, CTRL+F4 storm.\r\nF11 install H6/release; F12 test 0/0.005/0.02 for 60s; F10 release all. CTRL+F11/F12 blend. Rain/wind keys unchanged.\r\nStrict runtime pair and invariant lanes.\r\n",0);if(!base||!build_match()){report("INCOMPATIBLE",0,0);return 0;}report("WAITING_F7",0,0);
  int installed=0,attempted=0,last[6]={0,0,0,0,0,0};U32 priorHits=0,priorChanges=0;U64 stableSince=0,lastHit=0,lastReport=0;int stable=0; int wl[4]={0}, we[4], windAttempted=0; U32 wh=0,wc=0; U64 ws=0,wt=0; int cllast[2]={0},ce[2],cloudAttempted=0,cloudNext=0; U64 cloudDeadline=0; U32 ch=0,cc=0; U64 cs=0,ct=0; int fogAttempted=0,fogNext=0,pairLearned=0,pairBad=0;U32 pairCursor=0; U32 fh=0,fc=0; U64 fs=0,ft=0,fogDeadline=0; int paused[4]={0},wasfg=1; U64 lost=0,prevTick=0; int autoOn=0,autoPhase=1; U64 autoElapsed=0;U64 cmd[8]={0},pending[8]={0},cmdWait=0,lastPoll=0;
  for(;;){U64 now=GetTickCount64();U64 dt=prevTick?now-prevTick:0;prevTick=now;if(dt>100)dt=100;int fg=foreground(),edge[6];for(int i=0;i<6;i++){int v=key(0x74+i);edge[i]=fg&&v&&!last[i];last[i]=v;}
    for(int i=0;i<4;i++){int v=key(0x70+i);we[i]=fg&&v&&!wl[i];wl[i]=v;}
    for(int i=0;i<2;i++){int v=key(0x7a+i);ce[i]=fg&&v&&!cllast[i];cllast[i]=v;}
    if(!fg&&wasfg){paused[0]|=t.force;paused[1]|=w.force;paused[2]|=cl.force;paused[3]|=fog.force;lost=now;log("FOCUS_PAUSED\r\n");}
    if(fg&&!wasfg){if(paused[2])cloudDeadline+=now-lost;if(paused[3])fogDeadline+=now-lost;stableSince=ws=cs=fs=now;log("FOCUS_RETURN_REVALIDATING\r\n");}
    wasfg=fg;
    if(now-lastPoll>=200){lastPoll=now;if(read_command(cmd)){commandSeen=cmd[1];for(int i=0;i<8;i++)pending[i]=cmd[i];cmdWait=0;}}
    if(pending[2]==1&&fg){if(!windAttempted)we[0]=1;if(!attempted)edge[2]=1;if(!fogAttempted)ce[0]=1;}
    if(pending[2]==4){autoOn=0;for(int i=0;i<4;i++)paused[i]=0;t.force=w.force=cl.force=fog.force=0;for(int i=0;i<4;i++)ramps[i].active=0;commandDone=pending[1];commandResult="STOPPED";pending[2]=0;log("PANEL_STOP\r\n");lastReport=0;}
    if(edge[5]){for(int i=0;i<4;i++)paused[i]=0;if(pending[2]){commandDone=pending[1];commandResult="CANCELLED";pending[2]=0;}}

    int ctrl=key(0x11), preset=ctrl?(we[1]?1:we[2]?2:we[3]?3:0):0; if(preset)we[1]=we[2]=we[3]=0; int autoToggle=ctrl&&edge[0]; if(autoToggle)edge[0]=0; if(autoOn&&(preset||edge[5]||edge[0]||edge[1]||edge[2]||edge[3]||edge[4]||we[0]||we[1]||we[2]||we[3]||ce[0]||ce[1])){autoOn=0;log("AUTO_CANCEL_MANUAL\r\n");} int fe0=(!ctrl&&ce[0])||(fg&&pending[2]==1&&!fogAttempted), fe1=!ctrl&&ce[1];if(!ctrl||pending[2]==1){ce[0]=0;ce[1]=0;}
    if(fe0||fe1)paused[3]=0;if(ce[0]||ce[1])paused[2]=0;if(we[0]||we[1]||we[2]||we[3])paused[1]=0;if(edge[0]||edge[1]||edge[3]||edge[4])paused[0]=0;
    if(fe0&&!fogAttempted){fogAttempted=1;fogInstalled=install_fog();if(!fogInstalled)log("H6_INSTALL_FAILED\r\n");lastReport=0;}
    if(fogInstalled){
      U32 h=fog.hits;if(h!=fh){fh=h;ft=now;}
      if(!pairLearned&&!pairBad&&captureCount>=256){pairLearned=learn_pair();if(pairLearned){fs=now;log("FOG_PAIR_LEARNED\r\n");}else if(captureCount>=512){pairBad=1;log("FOG_PAIR_LEARN_FAILED\r\n");}}
      if(pairLearned&&!pairBad&&(!check_pair(&pairCursor)||fogRejected)){pairBad=1;log("FOG_PAIR_INVALIDATED_RESTART_REQUIRED\r\n");}
      fogStable=pairLearned&&!pairBad&&now-fs>=3000&&ft&&now-ft<700;
      if(!fg||!fogStable||edge[5]||fe0||(fog.force&&now>=fogDeadline)){if(fog.force)log("FOG_OVERRIDE_STOPPED\r\n");fog.force=0;}
      if(fg&&paused[3]&&pairBad)paused[3]=0; if(fg&&paused[3]&&fogStable){paused[3]=0;if(now<fogDeadline){fog.force=1;log("FOG_RESUMED\r\n");}}
      if(fe1){if(fg&&fogStable&&!edge[5]&&!fe0){static const U32 levels[]={0,0x3ba3d70au,0x3ca3d70au};fogLevel=fogNext*50;ramp_begin(3,&fog,levels[fogNext]);fog.force=0;fogNext=(fogNext+1)%3;fogDeadline=now+60000;fog.force=1;char msg[80],*q=msg;q=str(q,"FOG_OVERRIDE_PERCENT=");q=num(q,fogLevel);q=str(q,"\r\n");*q=0;log(msg);}else log("FOG_TEST_REFUSED_PAIR_NOT_READY\r\n");lastReport=0;}
    }else if(fe1)log("FOG_TEST_REFUSED_NOT_INSTALLED\r\n");
    if((edge[2]||ce[0])&&!attempted){attempted=1;installed=install();if(!installed)report("RAIN_INSTALL_FAILED",0,0);lastReport=0;}
    if(ce[0]&&!cloudAttempted){cloudAttempted=1;cloudInstalled=installed&&cloud_match();log(cloudInstalled?"BLEND_OBSERVATION_ENABLED_H1_H2_VALIDATED\r\n":"BLEND_SIGNATURE_OR_H5_FAILED\r\n");lastReport=0;}
    if(cloudInstalled){U32 h=cl.hits,c=cl.changes;U64 addr=cl.last;if(c!=cc){paused[2]=0;cc=c;cs=now;cl.force=0;log("BLEND_ADDRESS_CHANGE\r\n");}if(h!=ch){ch=h;ct=now;if(!cs)cs=now;}
      cloudStable=addr&&h>=30&&cs&&now-cs>=3000&&ct&&now-ct<700&&valid_bits(cl.natural);
      if(!fg||!cloudStable||edge[5]||ce[0]||(cl.force&&now>=cloudDeadline)){if(cl.force)log("BLEND_OVERRIDE_STOPPED\r\n");cl.force=0;}
      if(fg&&paused[2]&&cloudStable){paused[2]=0;if(addr==cl.target&&now<cloudDeadline){cl.force=1;log("BLEND_RESUMED\r\n");}}
      if(ce[1]){if(fg&&cloudStable&&!edge[5]&&!ce[0]){cloudLevel=cloudNext;cloudNext=(cloudNext==100)?0:cloudNext+50;ramp_begin(2,&cl,cloudLevel==0?0:cloudLevel==50?0x3f000000u:0x3f800000u);cl.force=0;cl.target=addr;cloudDeadline=now+60000;cl.force=1;char msg[64],*q=msg;q=str(q,"BLEND_OVERRIDE_PERCENT=");q=num(q,cloudLevel);q=str(q,"\r\n");*q=0;log(msg);}else log("BLEND_TEST_REFUSED_NOT_STABLE\r\n");lastReport=0;}
    }
    if(we[0]&&!windAttempted){windAttempted=1;windInstalled=install_wind();if(!windInstalled)log("H4_INSTALL_FAILED\r\n");lastReport=0;}
    if(windInstalled){U32 h=w.hits,c=w.changes;U64 addr=w.last;if(c!=wc){paused[1]=0;wc=c;ws=now;w.force=0;log("H4_ADDRESS_CHANGE\r\n");}if(h!=wh){wh=h;wt=now;if(!ws)ws=now;}
      windStable=addr&&h>=30&&ws&&now-ws>=3000&&wt&&now-wt<700&&valid_bits(w.natural);
      if(!fg||!windStable||edge[5]||we[0]){if(w.force)log("WIND_OVERRIDE_STOPPED\r\n");w.force=0;}
      if(fg&&paused[1]&&windStable){paused[1]=0;if(addr==w.target){w.force=1;log("WIND_RESUMED\r\n");}}
      if(we[1]||we[2]||we[3]){if(fg&&windStable&&!edge[5]&&!we[0]){windLevel=we[1]?0:we[2]?50:100;ramp_begin(1,&w,windLevel==0?0:windLevel==50?0x3f000000u:0x3f800000u);w.force=0;w.target=addr;w.force=1;char msg[64],*q=msg;q=str(q,"WIND_OVERRIDE_PERCENT=");q=num(q,windLevel);q=str(q,"\r\n");*q=0;log(msg);}else log("WIND_TEST_REFUSED_NOT_STABLE\r\n");lastReport=0;}
    }
    if(installed){U32 h=t.hits,c=t.changes;U64 addr=t.last;U32 bits=t.natural;if(c!=priorChanges){paused[0]=0;priorChanges=c;stableSince=now;if(t.force)log("OVERRIDE_STOPPED_ADDRESS_CHANGE\r\n");stop();}if(h!=priorHits){priorHits=h;lastHit=now;if(!stableSince)stableSince=now;}
      stable=addr!=0&&h>=30&&stableSince&&now-stableSince>=3000&&lastHit&&now-lastHit<700&&valid_bits(bits);
      if(!fg||!stable||edge[5]){if(t.force)log(edge[5]?"OVERRIDE_STOPPED_MANUAL\r\n":!fg?"OVERRIDE_STOPPED_FOCUS\r\n":"OVERRIDE_STOPPED_NOT_STABLE\r\n");stop();}
      if(fg&&paused[0]&&stable){paused[0]=0;if(addr==t.target){t.force=1;log("RAIN_RESUMED\r\n");}}
      if(edge[0]||edge[1]||edge[3]||edge[4]){if(fg&&stable&&!edge[5]){
        static const U32 levels[]={0,0x3e800000u,0x3f000000u,0x3f400000u,0x3f800000u};
        if(edge[3])rainLevel=0;else if(edge[4])rainLevel=4;else if(edge[0]&&!edge[1]&&rainLevel>0)rainLevel--;else if(edge[1]&&!edge[0]&&rainLevel<4)rainLevel++;
        rainPercent=rainLevel*25;ramp_begin(0,&t,levels[rainLevel]);stop();t.target=addr;t.force=1;
        char msg[64],*p=msg;p=str(p,"RAIN_OVERRIDE_PERCENT=");p=num(p,rainLevel*25);p=str(p,"\r\n");*p=0;log(msg);
      }else log("TEST_REFUSED_NOT_STABLE\r\n");lastReport=0;}
      if(now-lastReport>=1000||edge[5]){report(fog.force?"FOG_ACTIVE":fogStable?"FOG_READY":cl.force?"BLEND_ACTIVE":w.force?"WIND_ACTIVE":t.force?"RAIN_ACTIVE":cloudStable?"BLEND_READY":stable?"OBSERVATION_READY":"OBSERVATION_WAITING",1,stable);lastReport=now;}
    }else if(now-lastReport>=1000){report(fog.force?"FOG_ACTIVE":fogStable?"FOG_READY":cl.force?"BLEND_ACTIVE":w.force?"WIND_ACTIVE":cloudStable?"BLEND_READY":windStable?"WIND_READY":"WAITING",0,0);lastReport=now;}if(autoToggle&&!edge[5]){if(autoOn){autoOn=0;paused[0]=paused[1]=paused[3]=0;t.force=w.force=fog.force=0;log("AUTO_OFF\r\n");}else if(fg&&stable&&windStable&&fogStable&&!fogRejected){autoOn=1;autoPhase=1;autoElapsed=cycleMs;log("AUTO_ON\r\n");}else log("AUTO_REFUSED_NOT_READY\r\n");}
 if(autoOn&&fg){if(pairBad||fogRejected){autoOn=0;t.force=w.force=fog.force=0;paused[0]=paused[1]=paused[3]=0;log("AUTO_ABORT_FOG_INVALID\r\n");}else{autoElapsed+=dt;if(autoElapsed>=cycleMs&&stable&&windStable&&fogStable){preset=autoPhase;autoPhase=autoPhase==1?2:autoPhase==2?3:autoPhase==3?4:1;if(preset==4)preset=2;autoElapsed=0;log("AUTO_PHASE\r\n");}else if(autoElapsed>=cycleMs+15000){autoOn=0;t.force=w.force=fog.force=0;paused[0]=paused[1]=paused[3]=0;log("AUTO_ABORT_NOT_READY\r\n");}}}
 if(preset){if(fg&&stable&&windStable&&fogStable&&!edge[5]&&!fe0&&!ce[0]&&!we[0]&&!fogRejected){
 static const U32 rainGoals[]={0,0,0x3e800000u,0x3f800000u},windGoals[]={0,0,0x3f000000u,0x3f800000u},fogGoals[]={0,0,0x3ba3d70au,0x3ca3d70au};
 paused[0]=paused[1]=paused[3]=0;
 ramp_begin(0,&t,rainGoals[preset]);ramp_begin(1,&w,windGoals[preset]);ramp_begin(3,&fog,fogGoals[preset]);
 t.target=t.last;w.target=w.last;rainLevel=preset==3?4:preset==2?1:0;rainPercent=rainLevel*25;windLevel=preset==3?100:preset==2?50:0;fogLevel=windLevel;fogDeadline=now+(autoOn?(U64)cycleMs+15000:60000);t.force=w.force=fog.force=1;
 log(preset==1?"PRESET_DRY\r\n":preset==2?"PRESET_LIGHT_RAIN\r\n":"PRESET_STORM\r\n");lastReport=0;
 }else log("PRESET_REFUSED_NOT_READY\r\n");}
 if(pending[2]&&fg){cmdWait+=dt;
 if(pending[2]==1){if(installed&&windInstalled&&fogInstalled&&stable&&windStable&&fogStable){commandResult="READY";commandDone=pending[1];pending[2]=0;}else if(cmdWait>=20000){commandResult="NOT_READY";commandDone=pending[1];pending[2]=0;}}
 else if(stable&&windStable&&fogStable&&!fogRejected&&!edge[5]){
 transitionMs=(U32)pending[6]*1000;cycleMs=(U32)pending[7]*1000;
 paused[0]=paused[1]=paused[3]=0;
 if(pending[2]==2){autoOn=0;rainPercent=(int)pending[3];rainLevel=rainPercent/25;windLevel=(int)pending[4];fogLevel=(int)pending[5];
 ramp_begin(0,&t,floatbits(rainPercent/100.0f));ramp_begin(1,&w,floatbits(windLevel/100.0f));ramp_begin(3,&fog,floatbits(fogLevel*0.0002f));t.target=t.last;w.target=w.last;fogDeadline=now+1800000;t.force=w.force=fog.force=1;commandResult="APPLIED";log("PANEL_MANUAL\r\n");}
 else if(pending[2]==3){autoOn=1;autoPhase=1;autoElapsed=cycleMs;commandResult="AUTO_ON";log("PANEL_AUTO\r\n");}
 commandDone=pending[1];pending[2]=0;lastReport=0;
 }else if(cmdWait>=15000){commandDone=pending[1];commandResult="NOT_READY";pending[2]=0;lastReport=0;}}
 panelAuto=autoOn;
 ramp_tick(0,&t,paused[0],fg?dt:0);ramp_tick(1,&w,paused[1],fg?dt:0);ramp_tick(2,&cl,paused[2],fg?dt:0);ramp_tick(3,&fog,paused[3],fg?dt:0);Sleep(50);
  }}
BOOL WINAPI DllMain(HMODULE m,DWORD why,void*reserved){(void)reserved;if(why==1){self=m;DisableThreadLibraryCalls(m);HANDLE h=CreateThread(0,0,run,0,0,0);if(h)CloseHandle(h);}return 1;}
