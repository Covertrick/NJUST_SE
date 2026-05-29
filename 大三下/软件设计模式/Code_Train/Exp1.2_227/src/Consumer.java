import java.util.ArrayList;
import java.util.List;

public class Consumer {
    private String name;
    private String address;
    private List<Observer> observers = new ArrayList<>();

    public Consumer(String name, String address) {
        this.name = name;
        this.address = address;
    }

    // 注册观察者
    public void addObserver(Observer observer) {
        observers.add(observer);
    }

    // 移除观察者
    public void removeObserver(Observer observer) {
        observers.remove(observer);
    }

    // 通知所有观察者
    public void notifyObservers() {
        for (Observer observer : observers) {
            observer.update("New consumer added: " + name + " with address: " + address);
        }
    }

    // 新用户加入时触发通知
    public void newConsumerAdded() {
        // 执行一些新用户加入的操作
        System.out.println("New consumer added: " + name);

        // 通知所有观察者
        notifyObservers();
    }
}
