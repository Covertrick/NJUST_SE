import java.io.FileWriter;
import java.io.IOException;

public class FileLog implements Logger {
    @Override
    public void log(String message) {
        try (FileWriter writer = new FileWriter("log.txt", true)) {
            writer.write(message + "\n");
            System.out.println("日志已保存到文件: " + message);
        } catch (IOException e) {
            e.printStackTrace();
        }
    }
}
