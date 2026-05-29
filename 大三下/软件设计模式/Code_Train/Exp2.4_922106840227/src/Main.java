public class Main {
    public static void main(String[] args) {
        // 使用SQLServer数据库
        DatabaseTemplate sqlServer = new SQLServerDatabase();
        sqlServer.operateDatabase();

        System.out.println("------------------------");

        // 使用Oracle数据库
        DatabaseTemplate oracle = new OracleDatabase();
        oracle.operateDatabase();
    }
}
