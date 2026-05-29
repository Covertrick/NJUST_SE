public class Main {
    public static void main(String[] args) {
        // 创建一个新的消费者
        Consumer consumer = new Consumer("John Doe", "123 Elm Street, Springfield");

        // 创建观察者
        EmailService emailService = new EmailService();
        PostOfficeService postOfficeService = new PostOfficeService();

        // 注册观察者
        consumer.addObserver(emailService);
        consumer.addObserver(postOfficeService);

        // 模拟新消费者加入
        consumer.newConsumerAdded();
    }
}
