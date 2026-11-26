-- Count primes below 200000 by trial division, using % (same as primes_mod.mm)
local count = 0
local n = 2
while n < 200000 do
  local d = 2
  while true do
    if d * d > n then
      count = count + 1
      break
    end
    if n % d == 0 then
      break
    end
    d = d + 1
  end
  n = n + 1
end
print(count)
