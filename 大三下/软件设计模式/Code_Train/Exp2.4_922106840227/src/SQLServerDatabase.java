public class SQLServerDatabase extends DatabaseTemplate {
    @Override
    protected void connDB() {
        System.out.println("连接到SQL Server数据库");
    }
}
