public class DatabaseLog implements Logger {
    @Override
    public void log(String message) {
        // 这里实现数据库日志记录，示例为伪代码
        System.out.println("日志已保存到数据库: " + message);
        // 假设调用数据库API，将日志插入数据库
    }
}
