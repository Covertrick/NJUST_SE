public class OracleStatement implements Statement {
    @Override
    public void executeQuery() {
        System.out.println("执行Oracle数据库查询");
    }
}