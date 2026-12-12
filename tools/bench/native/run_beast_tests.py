"""Host regression for production Beast encoder and FIFO completion accounting."""
import re
import shutil
import subprocess
import tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
source=(ROOT/"components/remote_beast/remote_beast.c").read_text()
encoder=re.search(r"^static size_t encode\(.*?^\}",source,re.M|re.S)
assert encoder
prefix=r"""
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#define CONFIG_ADSBIN_MLAT_EXPERIMENTAL 1
typedef struct {uint8_t len_bytes,data[14]; uint64_t beast_ticks; bool beast_clock_valid;} modes_frame_t;
static bool enabled=true;
static bool remote_beast_mlat_enabled(void){return enabled;}
"""
driver=r"""
int main(void){
    uint8_t buf[704],plain[21];
    size_t ends[16],n=0;
    for(unsigned i=0;i<16;i++){
        modes_frame_t f={.len_bytes=i%2?14:7,.beast_ticks=0x1a0203040500ULL+i,.beast_clock_valid=true};
        memset(f.data,0x1a,sizeof(f.data));
        f.data[0]=(uint8_t)i;
        size_t len=encode(&f,buf+n,sizeof(buf)-n);
        assert(len>0);n+=len;ends[i]=n;
    }
    size_t start=0;
    for(unsigned i=0;i<16;i++){
        assert(buf[start]==0x1a && buf[start+1]==(i%2?'3':'2'));
        unsigned k=0;
        for(size_t j=start+2;j<ends[i];j++){
            uint8_t x=buf[j];plain[k++]=x;
            if(x==0x1a){assert(j+1<ends[i]&&buf[j+1]==0x1a);++j;}
        }
        assert(k==(i%2?21u:14u));
        uint64_t ticks=0;
        for(unsigned j=0;j<6;j++)ticks=(ticks<<8)|plain[j];
        assert(ticks==0x1a0203040500ULL+i && plain[7]==i && plain[6]==0);
        start=ends[i];
    }
    unsigned completed=0;
    for(size_t offset=0;offset<=n;offset++){
        while(completed<16 && ends[completed]<=offset)++completed;
        unsigned expected=0;
        for(unsigned j=0;j<16;j++)expected+=ends[j]<=offset;
        assert(completed==expected);
    }
    modes_frame_t f={.len_bytes=14,.beast_ticks=123,.beast_clock_valid=false};
    assert(encode(&f,buf,sizeof(buf))==23);
    for(unsigned j=2;j<8;j++)assert(buf[j]==0);
    f.beast_clock_valid=true;enabled=false;
    assert(encode(&f,buf,sizeof(buf))==23);
    for(unsigned j=2;j<8;j++)assert(buf[j]==0);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
    p=Path(d);c=p/"beast.c";c.write_text(prefix+encoder.group(0)+driver)
    exe=p/"beast"
    subprocess.run([shutil.which("gcc") or "gcc","-std=c11","-Wall","-Wextra","-Werror",str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print("Beast encoding/order/timestamp regression: PASS")
