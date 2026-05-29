package L03_Observer;
import java.util.ArrayList;
interface Subject {
    void registerObserver(Observer o);
    void removeObserver(Observer o);
    void notifyObservers();
}

interface Observer {
    void update(Consumer consumer);
}

class Consumer implements Subject {
    private String name;
    private String address;
    private ArrayList<Observer> observers;

    public Consumer(String name, String address) {
        this.name = name;
        this.address = address;
        this.observers = new ArrayList<>();
    }

    public String getName() {
        return name;
    }

    public String getAddress() {
        return address;
    }

    // 注册观察者
    public void registerObserver(Observer o) {
        observers.add(o);
    }

    // 移除观察者
    public void removeObserver(Observer o) {
        observers.remove(o);
    }

    // 通知所有观察者
    public void notifyObservers() {
        for (Observer observer : observers) {
            observer.update(this);
        }
    }

    // 新用户加入系统，触发通知
    public void addConsumer() {
        System.out.println("新消费者加入系统：" + name);
        notifyObservers(); // 通知所有观察者进行相应的操作
    }
}
class WelcomeEmailSender implements Observer {
    private Subject consumer;
    WelcomeEmailSender(Subject subject){
        this.consumer = subject;
        consumer.registerObserver(this);
    }
    @Override
    public void update(Consumer consumer) {
        // 向消费者发送欢迎邮件
        System.out.println("发送欢迎邮件给: " + consumer.getName() + "，邮件地址: " + consumer.getAddress());
    }
}
class AddressVerificationService implements Observer {
    private Subject consumer;
    AddressVerificationService(Subject subject){
        this.consumer = subject;
        consumer.registerObserver(this);
    }
    @Override
    public void update(Consumer consumer) {
        // 向邮局查证消费者地址
        System.out.println("向邮局查证地址: " + consumer.getAddress());
    }
}

public class Customer_Test {
    public static void main(String[] args) {
        // 创建新的消费者
        Consumer consumer = new Consumer("张三", "北京市朝阳区");

        // 创建观察者
        WelcomeEmailSender emailSender = new WelcomeEmailSender(consumer);
        AddressVerificationService addressService = new AddressVerificationService(consumer);

        // 消费者加入系统，触发通知
        consumer.addConsumer();
    }
}
