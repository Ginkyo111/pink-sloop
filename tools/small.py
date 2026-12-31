import sys
s=open('felucca.c',encoding='latin-1').read()
for f in sys.argv[1:]:
    a='#include "%s"'%f; assert a in s,f
    s=s.replace(a,'#pragma clang attribute push(__attribute__((minsize)), apply_to = function)\n'+a+'\n#pragma clang attribute pop\n//',1)
open('felucca.c','w',encoding='latin-1').write(s)
