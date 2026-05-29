import java.util.Scanner;

public class Main {
    public static void main(String[] args) {
        // 模拟从配置文件中读取数据库类型
        Scanner scanner = new Scanner(System.in);
        System.out.print("请输入数据库类型（Oracle/MySQL）：");
        String dbType = scanner.nextLine();

        // 根据配置文件选择合适的工厂
        DatabaseFactory factory = getFactory(dbType);

        // 使用工厂创建连接和语句
        Connection connection = factory.createConnection();
        Statement statement = factory.createStatement();

        // 执行操作
        connection.connect();
        statement.executeQuery();

        scanner.close();
    }

    // 根据数据库类型返回不同的工厂
    private static DatabaseFactory getFactory(String dbType) {
        if ("Oracle".equalsIgnoreCase(dbType)) {
            return new OracleDatabaseFactory();
        } else if ("MySQL".equalsIgnoreCase(dbType)) {
            return new MySQLDatabaseFactory();
        } else {
            throw new IllegalArgumentException("不支持的数据库类型: " + dbType);
        }
    }
}
