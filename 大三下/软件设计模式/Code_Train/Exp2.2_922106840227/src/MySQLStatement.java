public class MySQLStatement implements Statement {
    @Override
    public void executeQuery() {
        System.out.println("执行MySQL数据库查询");
    }
}