# Subroutines with jsr/ret: prints gcd(a, b) for three pairs.
# "gcd" takes [x] and [y] and leaves the result in [x].
res x 500
res y 501
res t 502

mov [x] $1071
mov [y] $462
jsr gcd             # 21
jsr show
mov [x] $84
mov [y] $36
jsr gcd             # 12
jsr show
mov [x] $17
mov [y] $5
jsr gcd             # 1
jsr show
hlt                 # end of the main program

tag gcd             # Euclid with the mod instruction
cmp [y] $0
je gcd_end
mov [t] [x]
mod [t] [y]
mov [x] [y]
mov [y] [t]
jmp gcd
tag gcd_end
ret

tag show            # prints [x]
mov [arg0] [x]
cll print
ret
