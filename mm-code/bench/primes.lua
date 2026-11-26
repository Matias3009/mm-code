-- Count primes below 200000 by trial division (same algorithm as primes.mm)
local count = 0
local n = 2
while n < 200000 do
  local d = 2
  while true do
    if d * d > n then
      count = count + 1
      break
    end
    if n - (n // d) * d == 0 then
      break
    end
    d = d + 1
  end
  n = n + 1
end
print(count)
