#!/usr/bin/env bash
# Run the worker synchronously with a fake transport. No HID device access.
set -euo pipefail
PROJECT=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -f "$work/preview_test.c" "$work/preview_test"; rmdir "$work"' EXIT
cd "$work"
src="$PROJECT/studio/discovery.c"
cat > preview_test.c <<'EOF'
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
typedef unsigned char BYTE;
typedef void *HANDLE; typedef int BOOL,DWORD,WCHAR;
#define TRUE 1
#define FALSE 0
#define WINAPI
#define INVALID_HANDLE_VALUE ((void*)-1)
#define CreateFileW(...) ((void*)1)
#define CloseHandle(x) ((void)0)
static int scan(WCHAR **p){*p=calloc(1,4);return 1;}
static BYTE mode[6]={2,0,20,1,2,60},reply[33];
static int paired, frames, changes, corrupt;
static BOOL transfer(HANDLE dev, BOOL send, BYTE *b){
 assert(dev);
 if(!send){memcpy(b,reply,33);return 1;}
 memcpy(reply,b,33);
 BYTE *r=reply+1;
 if(r[0]==0xfe){assert(r[2]==0xa7);r[0]=6;r[2]=0;r[12]=1;if(paired)memcpy(r+13,"HSRG\1\1",6);}
 else if(r[0]==0x11)r[1]=8;
 else if(r[0]==8){
 switch(r[1]){
 case 0x40:r[2]=1;r[4]=128;break;
 case 0x41:memcpy(r+2,mode,6);break;
 case 0x42:r[2]=1;r[4]=2;break;
 case 0x43:r[2]=68;break;
 case 0x44:break;
 default:abort();}
 }else{
 assert(r[0]==7);
 if(r[1]==0x41){changes++;memcpy(mode,r+2,6);}
 else {assert(r[1]==0x42 && paired && r[2]==frames%8*9 && r[4]==(frames%8==7?5:9));frames++;if(corrupt)r[5]++;}
 }
 return 1;
}
EOF
sed -n '/^static BOOL query(/,/^\/\/ 0 polls/{ /^\/\/ 0 polls/!p; }' "$src" >> preview_test.c
cat >> preview_test.c <<'EOF'
static int job(int j){live.job=j;run_preview(NULL);return live.result;}
int main(void){
 assert(job(MAP)==-5 && !frames && !changes && !live.dev);
 paired=1;
 assert(job(MAP)==2 && !changes);
 paired=0;
 assert(job(FRAME)==-5 && !frames && !changes);
 paired=1;
 assert(job(MAP)==2);
 live.frame[2]=129;
 assert(job(FRAME)==-6 && !frames);
 live.frame[2]=80;
 assert(job(MAP)==2 && job(FRAME)==0 && frames==8 && changes==1 && mode[0]==1);
 assert(job(FRAME)==0 && frames==16 && changes==1);
 assert(job(STOP)==0 && changes==2 && mode[0]==2);
 assert(job(MAP)==2 && job(FRAME)==0);
 corrupt=1;
 assert(job(FRAME)==-1 && mode[0]==2 && !live.dev);
 puts("PASS stock, missing peer, brightness, repeated frames, stop, corrupted echo rollback");
}
EOF
gcc -Wall -Werror preview_test.c -o preview_test && ./preview_test
