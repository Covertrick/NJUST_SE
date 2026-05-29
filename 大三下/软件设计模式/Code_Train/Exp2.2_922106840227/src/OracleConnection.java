public class OracleConnection implements Connection {
    @Override
    public void connect() {
        System.out.println("连接到Oracle数据库");
    }
}