# Prints "Hola!" with the native function putc ('c' is a char literal)
mov [arg0] $'H'
cll putc
mov [arg0] $'o'
cll putc
mov [arg0] $'l'
cll putc
mov [arg0] $'a'
cll putc
mov [arg0] $'!'
cll putc
mov [arg0] $'\n'
cll putc
