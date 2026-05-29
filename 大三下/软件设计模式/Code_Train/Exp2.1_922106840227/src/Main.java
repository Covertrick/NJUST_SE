import java.util.Scanner;

public class Main {
    public static void main(String[] args) {
        Scanner scanner = new Scanner(System.in);

        // 用户选择日志类型
        System.out.print("请输入日志类型（文件/数据库）: ");
        String logType = scanner.nextLine();

        // 获取对应的日志记录器
        Logger logger = LoggerFactory.getLogger(logType);

        // 使用日志记录器记录日志
        String message = "这是一条日志信息";
        logger.log(message);

        scanner.close();
    }
}
