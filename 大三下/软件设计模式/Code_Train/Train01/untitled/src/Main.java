import First_Test.Demo1;

public class Main {
    public static void main(String[] args) {
        // 正确的方式是通过类名来调用 Demo1 类中的静态 main 方法
        Demo1.main(args); // 调用 Demo1 类的 main 方法

        System.out.println("Hello world!");
    }
}