# Bubble sort of 8 numbers at 600..607.
<<<<<<< HEAD
# mmcode can WRITE through a pointer (*[p]) but not READ through one,
# so it uses the native function "load" (arg0 = memory[arg0]).
=======
# Reads and writes through pointers: *[p] works as source and destination.
>>>>>>> 394d6b2 (Heavy AI optimization!)
res n   500
res i   501
res j   502
res pj  503         # address of arr[j]
res pk  504         # address of arr[j+1]
res a   505
res b   506
res lim 507

mov 600 $29
mov 601 $3
mov 602 $71
mov 603 $14
mov 604 $-8
mov 605 $42
mov 606 $0
mov 607 $15
mov [n] $8

mov [i] $0
tag outer
mov [lim] [n]       # lim = n - 1 - i
sub [lim] $1
sub [lim] [i]
cmp [lim] $0
jle done
mov [j] $0
tag inner
cmp [j] [lim]
jge next_i
mov [pj] $600       # pj = &arr[j], pk = &arr[j+1]
add [pj] [j]
mov [pk] [pj]
add [pk] $1
<<<<<<< HEAD
mov [arg0] [pj]     # a = arr[j]
cll load
mov [a] [arg0]
mov [arg0] [pk]     # b = arr[j+1]
cll load
mov [b] [arg0]
=======
mov [a] *[pj]       # a = arr[j]
mov [b] *[pk]       # b = arr[j+1]
>>>>>>> 394d6b2 (Heavy AI optimization!)
cmp [a] [b]
jle no_swap
mov *[pj] [b]       # swap
mov *[pk] [a]
tag no_swap
add [j] $1
jmp inner
tag next_i
add [i] $1
jmp outer
tag done

mov [arg0] $600
mov [arg1] $8
cll dump
