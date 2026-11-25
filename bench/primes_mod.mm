# Count primes below 200000 by trial division, using the mod instruction.
# Result in cell 200.
res count 200
res n     201
res d     202
res t     203

mov [count] $0
mov [n] $2
tag next_n
cmp [n] $200000
jge done
mov [d] $2
tag next_d
mov [t] [d]
mul [t] [d]
cmp [t] [n]
jg is_prime
mov [t] [n]
mod [t] [d]
cmp [t] $0
je not_prime
add [d] $1
jmp next_d
tag is_prime
add [count] $1
tag not_prime
add [n] $1
jmp next_n
tag done
