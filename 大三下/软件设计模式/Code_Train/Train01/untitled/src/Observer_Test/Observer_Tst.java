package Observer_Test;

import java.util.Enumeration;
import java.util.Vector;

interface Observer{
    public void update();
}

class Observer1 implements Observer{
    @Override
    public void update(){
        System.out.println("observer1 has received!");
    }
}
class Observer2 implements Observer{
    @Override
    public void update(){
        System.out.println("observer2 has received!");
    }
}
interface Subject{
    public void add(Observer observer);
    public void del(Observer observer);
    public void notifyObserver();
    public void operation();
}
abstract class AbstractSubject implements Subject{
    private Vector<Observer> vector = new Vector<Observer>();

    @Override
    public void add(Observer observer) {
        vector.add(observer);
    }
    @Override
    public void del(Observer observer) {
        vector.remove(observer);
    }

    @Override
    public void notifyObserver() {
        Enumeration<Observer> enumeration = vector.elements();
        while (enumeration.hasMoreElements()){
            enumeration.nextElement().update();
        }
    }
}

class MySubject extends AbstractSubject{
    @Override
    public void  operation(){
        System.out.println("update self!");
        notifyObserver();
    }
}
public class Observer_Tst {

    public static void main(String[] args) {
        Subject subject = new MySubject();
        subject.add(new Observer1());
        subject.add(new Observer2());

        subject.operation();
    }
}
