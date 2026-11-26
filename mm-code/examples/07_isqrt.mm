# Integer square root (Newton's method): isqrt(123456789) = 11111
res n 500
res x 501
res y 502
res t 503

mov [n] $123456789
mov [x] [n]
mov [y] [x]         # y = (x + 1) / 2
add [y] $1
shr [y] $1
tag loop
cmp [y] [x]         # while y < x
jge done
mov [x] [y]
mov [t] [n]         # y = (x + n / x) / 2
div [t] [x]
add [t] [x]
shr [t] $1
mov [y] [t]
jmp loop
tag done

mov [arg0] [x]
cll print
