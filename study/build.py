import os
from pathlib import Path
import subprocess

out=Path('.work').absolute()
out.mkdir(exist_ok=True)
os.environ['TMPDIR']=str(out)
cxx=os.environ.get('CXX','g++')
flags=['-std=c++20','-O3','-march=native','-DNDEBUG','-fno-math-errno']
if 'GXX_ROOT' in os.environ:
    root = Path(os.environ['GXX_ROOT']).absolute()/'usr'
    spec = 'x86_64-redhat-linux/14'
    cxx = str(root/'bin/g++')
    flags.extend(['-B'+str(root/'libexec/gcc'/spec)+'/', '-B/usr/libexec/gcc/'+spec+'/',
                  '-B/usr/lib/gcc/'+spec+'/', '-isystem',str(root/'include/c++/14'),
                  '-isystem',str(root/'include/c++/14/x86_64-redhat-linux'),
                  '-isystem',str(root/'include/c++/14/backward'),'-L'+str(root/'lib/gcc'/spec),
                  '-Wl,-rpath,'+str(root/'lib64')])
subprocess.run([cxx,*flags,'-fPIC','-shared','benchmark.cpp','-o',out/'libregimes.so'],check=True)
subprocess.run([cxx,*flags,'speed.cpp','-L'+str(out),'-lregimes','-Wl,-rpath,$ORIGIN','-o',out/'speedrun'],check=True)
