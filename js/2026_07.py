from z3 import *
import re

s = Solver()


# file = open("../2026/inputs/07_example.txt", 'r')
file = open("../2026/inputs/07_real.txt", 'r')

lines = file.readlines()

Variable = Real

i = 0
for line in lines:
    line = line.strip()
    if line == "":
        continue


    a = re.fullmatch(r"([A-Z]+) is at ([0-9]+),([0-9]+)", line)
    if a:
        s.add(Variable(a[1] + ":x") == int(a[2]))
        s.add(Variable(a[1] + ":y") == int(a[3]))
        continue

    a = re.fullmatch(r"([A-Z]+) is (-?\+?[0-9]+),(-?\+?[0-9]+) from ([A-Z]+)", line)
    if a:
        s.add(Variable(a[1] + ":x") == int(a[2]) + Variable(a[4] + ":x"))
        s.add(Variable(a[1] + ":y") == int(a[3]) + Variable(a[4] + ":y"))
        continue

    a = re.fullmatch(r"([A-Z]+) is between ([A-Z]+) and ([A-Z]+)", line)
    if a:
        s.add(Variable(a[1] + ":x") * 2 == Variable(a[2] + ":x") + Variable(a[3] + ":x"))
        s.add(Variable(a[1] + ":y") * 2 == Variable(a[2] + ":y") + Variable(a[3] + ":y"))

        continue

for idx, c in enumerate(s.assertions()):
    print(f"{idx}: {c}")

print(s.check())

mod = s.model()

what = "X"

print("{},{}".format(str(mod[Variable(what+':x')]), str(mod[Variable(what+':y')])))

# x=  17140 y=  14715