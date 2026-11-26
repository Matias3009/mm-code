# Count primes below 200000 by trial division (same algorithm as primes.mm)
count = 0
n = 2
while n < 200000:
    d = 2
    while True:
        if d * d > n:
            count += 1
            break
        if n - (n // d) * d == 0:
            break
        d += 1
    n += 1
print(count)
