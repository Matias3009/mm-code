# Reads integers from stdin until 0 and prints their sum
res sum 500

mov [sum] $0
tag loop
cll read            # arg0 = next integer
cmp [arg0] $0
je done
add [sum] [arg0]
jmp loop
tag done

mov [arg0] [sum]
cll print
