package First_Test;

// Flyable interface
interface Flyable {
    void fly();
}

// Quackable interface
interface Quackable {
    void quack();
}

// Duck class, common functionality for all ducks
abstract class Duck {
    public abstract void display();
}

class ShitDuck extends Duck implements Flyable,Quackable{
    public class aa {
        {
            System.out.println("I'm a Mallard Duck!");
        }
    }

    @Override
    public void display(){
        System.out.println("ABBA");
    }

    @Override
    public void fly(){
    }

    @Override
    public void quack(){

    }
}
// MallardDuck class, which can fly and quack
class MallardDuck extends Duck implements Flyable, Quackable {
    @Override
    public void display() {
        System.out.println("I'm a Mallard Duck!");
    }

    @Override
    public void fly() {
        System.out.println("I can fly!");
    }

    @Override
    public void quack() {
        System.out.println("Quack!");
    }
}

// RedheadDuck class, which can fly and quack
class RedheadDuck extends Duck implements Flyable, Quackable {
    @Override
    public void display() {
        System.out.println("I'm a Redhead Duck!");
    }

    @Override
    public void fly() {
        System.out.println("I can fly!");
    }

    @Override
    public void quack() {
        System.out.println("Quack!");
    }
}

// RubberDuck class, which can't fly but can quack
class RubberDuck extends Duck implements Quackable {
    @Override
    public void display() {
        System.out.println("I'm a Rubber Duck!");
    }

    @Override
    public void quack() {
        System.out.println("Squeak!");
    }
}

// DecoyDuck class, which neither flies nor quacks
class DecoyDuck extends Duck {
    @Override
    public void display() {
        System.out.println("I'm a Decoy Duck!");
    }
}

// Main class to test the ducks
public class DuckSimulator {
    public static void main(String[] args) {
        Duck mallard = new MallardDuck();
        Duck redhead = new RedheadDuck();
        Duck rubber = new RubberDuck();
        Duck decoy = new DecoyDuck();

        mallard.display();
        ((Flyable) mallard).fly();
        ((Quackable) mallard).quack();

        redhead.display();
        ((Flyable) redhead).fly();
        ((Quackable) redhead).quack();

        rubber.display();
        ((Quackable) rubber).quack();

        decoy.display();
    }
}
