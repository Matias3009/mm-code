# fibonacci(n): returns the n-th Fibonacci number (F(0) = 0, F(1) = 1)
# fibonacci(30) = 832040. Change n below (max 46 with int cells).
res n 500
res a 501           # F(i)
res b 502           # F(i+1)
res t 503

mov [n] $30

mov [a] $0
mov [b] $1
tag loop
cmp [n] $0          # repeat n times
jle done
mov [t] [a]         # (a, b) = (b, a + b)
add [t] [b]
mov [a] [b]
mov [b] [t]
sub [n] $1
jmp loop
tag done

mov [arg0] [a]      # result
cll print
