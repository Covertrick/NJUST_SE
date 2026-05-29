public class EmailService implements Observer {
    @Override
    public void update(String message) {
        System.out.println("Sending welcome email to the new consumer: " + message);
    }
}
