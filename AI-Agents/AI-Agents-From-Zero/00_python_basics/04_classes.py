# A class is a blueprint for objects that have data (attributes)
# and behaviour (methods). Every agent in this course is a class.

class Robot:
    def __init__(self, name):          # runs when a Robot is created
        self.name = name               # self = this particular robot
        self.memory = []

    def remember(self, fact):
        self.memory.append(fact)

    def recall(self):
        if not self.memory:
            return f"{self.name} remembers nothing."
        return f"{self.name} remembers: " + "; ".join(self.memory)


r1 = Robot("Robo")
r2 = Robot("Unit-7")
r1.remember("the user likes tea")
r1.remember("the meeting is at 3pm")
print(r1.recall())
print(r2.recall())          # each object has its own memory


# Inheritance: a new class that reuses and extends another one
class PoliteRobot(Robot):
    def recall(self):
        return "If I may say so... " + super().recall()


p = PoliteRobot("Jeeves")
p.remember("the user is busy")
print(p.recall())
