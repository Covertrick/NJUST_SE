public class PostOfficeService implements Observer {
    @Override
    public void update(String message) {
        System.out.println("Verifying consumer address: " + message);
    }
}
