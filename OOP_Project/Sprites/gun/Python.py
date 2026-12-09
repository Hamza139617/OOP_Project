#LEC 1 | Python programming for everyone

#Q1: 
# Python is one of the most popular programming languages because it is easy to learn and has a simple, readable syntax. Beginners can understand and write Python code quickly, while professionals use it to build powerful applications. Python also has a large collection of libraries and a strong community, making it useful for many different types of software development.

#Q2:
#  Web Development – Building websites and web applications (e.g., Django, Flask).
#  Data Science – Data analysis, visualization, and machine learning.
#  Automation – Automating repetitive tasks such as file management, web scraping, and report generation.


print("\nLEC 2 | start with coding")
print("Hello World")

print("\nLEC 3 | Python basics and tasks")
a=2
b=4.5
string = "Hello"
flag = True
print  (f"Type of a (2): {type(a)}")
print  (f"Type of b (4.5): {type(b)}")
print  (f"Type of string (\"Hello\"): {type(string)}")
print  (f"Type of flag (True): {type(flag)}")

print("\nLEC 4 | Data types,variables and operators")
a,b=10,20
print("a =", a)
print("b =", b)
print(f"a + b = {a + b}")
print(f"a - b = {a - b}")
print(f"a * b = {a * b}")
print(f"a / b = {a / b}")
print(f"a % b = {a % b}")

c,d=4.5,2.0
print(f"c + d = {c + d}")
print(f"c - d = {c - d}")
print(f"c * d = {c * d}")
print(f"c / d = {c / d}")
print(f"c % d = {c % d}")

str1 = "Hello"
str2 = "World"
concatenated = str1 + " " + str2
print(f"Concatenated string: {concatenated}")
print(f"str1 repeated 3 times: {str1 * 3}")


print("\nLEC 5 | Variable concepts contiued")
a=input("Enter a number: ")
b=input("Enter another number: ")

print(f"You entered: a = {a} and b = {b}")

a,b=b,a
print(f"After swapping, a is: {a} and b is: {b}")


print("\nLEC 6 | Python advanced concepts - inputs ")
age=int(input("Enter your age: "))
name=input("Enter your name: ")
gpa=float(input("Enter your GPA: "))
print(f"Hello {name}, your age is {age} and your GPA is {gpa}.")

print("\nLEC 7 | Building Q/A Function + Task practice")
def calculate_area(length, width):
	area = length * width
	return area

#Ex1
l= 5
w = 3
area = calculate_area(l, w)
print(f"The area of the rectangle with length {l} and width {w} is: {area}")
#Ex2
l=33
w= 12
area = calculate_area(l, w)
print(f"The area of the rectangle with length {l} and width {w} is: {area}")
#Ex3
l= 7
w= 9
area = calculate_area(l, w)
print(f"The area of the rectangle with length {l} and width {w} is: {area}")

print("\nLEC 8 | Python operators")

# Assign values to variables
a = 10
b = 3
print("a =", a)
print("b =", b)
#ARITHMETIC OPERATORS

# Addition
print("a + b =", a + b)

# Subtraction
print("a - b =", a - b)

# Multiplication
print("a * b =", a * b)

# Division (returns float)
print("a / b =", a / b)

# Modulus (remainder)
print("a % b =", a % b)

# Floor Division (quotient without decimal)
print("a // b =", a // b)

# Exponent (power)
print("a ** b =", a ** b)


#COMPARISON OPERATORS

# Equal to
print("a == b :", a == b)

# Not equal to
print("a != b :", a != b)

# Greater than
print("a > b :", a > b)

# Less than
print("a < b :", a < b)

# Greater than or equal to
print("a >= b :", a >= b)

# Less than or equal to
print("a <= b :", a <= b)


#LOGICAL OPERATORS

x = True
y = False

# AND: True if both are True
print("x and y =", x and y)

# OR: True if at least one is True
print("x or y =", x or y)

# NOT: Reverses the Boolean value
print("not x =", not x)
print("not y =", not y)