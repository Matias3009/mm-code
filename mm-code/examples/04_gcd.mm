# Euclid: gcd(1071, 462) = 21
res a 500
res b 501
res q 502
res r 503

mov [a] $1071
mov [b] $462
tag loop
cmp [b] $0
je done
mov [q] [a]         # r = a mod b = a - (a / b) * b
div [q] [b]
mul [q] [b]
mov [r] [a]
sub [r] [q]
mov [a] [b]
mov [b] [r]
jmp loop
tag done

mov [arg0] [a]
cll print
