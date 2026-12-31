import re,sys
# noinl.py minlines files... : UI_SMALL functions of at least minlines lines get noinline
n=int(sys.argv[1])
for f in sys.argv[2:]:
    L=open(f,encoding='latin-1').read().split('\n'); c=0
    for i,l in enumerate(L):
        if l.startswith('UI_SMALL static ') and '(' in l and ';' not in l.split('/*')[0] and '=' not in l.split('(')[0] and not l.rstrip().endswith('}'):
            j=i
            while j<len(L) and L[j]!='}': j+=1
            if j-i>=n: L[i]=l.replace('UI_SMALL static ','UI_SMALL __attribute__((noinline)) static ',1); c+=1
    open(f,'w',encoding='latin-1').write('\n'.join(L)); print(f,c)
