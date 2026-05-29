package Abstract_Factory;

interface Sender{
    public void Send();
}

class snsSender implements Sender{
    @Override
    public void Send(){
        System.out.println("This is A snsSender.");
    }
}

class mailSender implements Sender{
    @Override
    public void Send(){
        System.out.println("This is A mailSender.");
    }
}

interface Factory{
    public Sender produce();
}

class snsFactory implements  Factory{
    @Override
    public Sender produce(){
        return new snsSender();
    }
}

class mailFactory implements Factory{
    @Override
    public Sender produce(){
        return new mailSender();
    }
}

public class AbstractFactory {
    public static void main(String[] args){
        Factory factory = new mailFactory();
        Sender sender = factory.produce();
        sender.Send();
    }

}
