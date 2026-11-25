<<<<<<< HEAD
# Prints "Hola!" with the native function putc
mov [arg0] $72      # H
cll putc
mov [arg0] $111     # o
cll putc
mov [arg0] $108     # l
cll putc
mov [arg0] $97      # a
cll putc
mov [arg0] $33      # !
cll putc
mov [arg0] $10      # newline
=======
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
>>>>>>> 394d6b2 (Heavy AI optimization!)
cll putc
