// 抽象工厂接口
public interface DatabaseFactory {
    Connection createConnection();
    Statement createStatement();
}
