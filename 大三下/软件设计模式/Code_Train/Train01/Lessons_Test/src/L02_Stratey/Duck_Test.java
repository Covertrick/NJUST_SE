package L02_Stratey;
interface FlyBehavior {
    public void fly();
}
class FlyWithWings implements FlyBehavior {
    public void fly() {
        System.out.println("I'm flying!!");
    }
}

interface QuackBehavior {
    public void quack();
}
 class Quack implements QuackBehavior {
    public void quack() {
        System.out.println("Quack");
    }
}

abstract class Duck {
    FlyBehavior flyBehavior;
    QuackBehavior quackBehavior;
    public Duck() {}
    abstract void display();

    public void performFly() {
        flyBehavior.fly();
    }
    public void performQuack() {
        quackBehavior.quack();
    }

    public void swim() {
        System.out.println("All ducks float, even decoys!");
    }
}

public class Duck_Test {
}
