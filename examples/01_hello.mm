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
cll putc
