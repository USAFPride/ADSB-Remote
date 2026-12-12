"""Compile and exercise the actual shared position policy on native GCC."""
import os
import shutil
import subprocess
import tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
SOURCE=r"""
#include "position_policy.h"
#include <assert.h>
int main(void){
    assert(!adsbin_position_coordinates_valid(NAN,0));
    assert(!adsbin_position_coordinates_valid(91,1));
    assert(!adsbin_position_coordinates_valid(0,0));
    assert(adsbin_position_in_range(10,11,10,10,500));
    assert(!adsbin_position_in_range(-70,-140,10,10,500));
    assert(adsbin_position_in_range(0,179.9,0,-179.9,180));
    assert(!adsbin_position_in_range(10,14,10,10,180));
    assert(adsbin_position_motion_valid(10,10.01,1000000,10,10,0));
    assert(!adsbin_position_motion_valid(10,20,1000000,10,10,0));
    assert(!adsbin_position_motion_valid(10,10,0,10,10,1000000));
    return 0;
}
"""
def main():
    cc=os.environ.get("ADSBIN_HOST_CC") or shutil.which("gcc")
    assert cc
    with tempfile.TemporaryDirectory() as d:
        p=Path(d); src=p/"position.c"; src.write_text(SOURCE)
        exe=p/("position.exe" if os.name=="nt" else "position")
        subprocess.run([cc,"-std=c11","-Wall","-Wextra","-Werror","-O2",
            "-I",str(ROOT/"components/common/include"),str(src),"-lm","-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    print("Position policy: PASS")
if __name__=="__main__":main()
