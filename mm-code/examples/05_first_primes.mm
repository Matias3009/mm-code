# Prints the first 10 primes, then stops with "cll halt"
res count 500
res n     501
res d     502
res q     503
res t     504

mov [count] $0
mov [n] $2
tag next_n
mov [d] $2
tag next_d
mov [t] [d]         # if d*d > n, n is prime
mul [t] [d]
cmp [t] [n]
jg is_prime
mov [q] [n]         # t = n mod d
div [q] [d]
mul [q] [d]
mov [t] [n]
sub [t] [q]
cmp [t] $0
je not_prime
add [d] $1
jmp next_d

tag is_prime
mov [arg0] [n]
cll print
add [count] $1
cmp [count] $10
jl not_prime
cll halt            # stop the program from C++

tag not_prime
add [n] $1
jmp next_n
