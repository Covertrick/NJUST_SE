public class MySQLConnection implements Connection {
    @Override
    public void connect() {
        System.out.println("连接到MySQL数据库");
    }
}