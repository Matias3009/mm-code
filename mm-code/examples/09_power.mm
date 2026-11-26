# Fast exponentiation (square and multiply): 3^13 = 1594323
res base   500
res exp    501
res result 502
res t      503

mov [base] $3
mov [exp] $13
mov [result] $1
tag loop
cmp [exp] $0
je done
mov [t] [exp]       # if (exp & 1) result *= base
and [t] $1
cmp [t] $0
je skip
mul [result] [base]
tag skip
mul [base] [base]
shr [exp] $1
jmp loop
tag done

mov [arg0] [result]
cll print
