# 10! = 3628800
res n   500
res acc 501

mov [n] $10
mov [acc] $1
tag loop
cmp [n] $1
jle done
mul [acc] [n]
sub [n] $1
jmp loop
tag done

mov [arg0] [acc]
cll print
