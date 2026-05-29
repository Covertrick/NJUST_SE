public class LoggerFactory {
    public static Logger getLogger(String logType) {
        if ("文件".equalsIgnoreCase(logType)) {
            return new FileLog();
        } else if ("数据库".equalsIgnoreCase(logType)) {
            return new DatabaseLog();
        } else {
            throw new IllegalArgumentException("未知的日志类型: " + logType);
        }
    }
}
