public abstract class DatabaseTemplate {
    // 模板方法，定义了数据库操作的固定步骤
    public void operateDatabase() {
        connDB();   // 连接数据库
        openDB();   // 打开数据库
        useDB();    // 使用数据库
        closeDB();  // 关闭数据库
    }

    // 抽象方法，由子类实现
    protected abstract void connDB();

    // 具体方法，子类可以重用或重写
    protected void openDB() {
        System.out.println("打开数据库");
    }

    protected void useDB() {
        System.out.println("使用数据库");
    }

    protected void closeDB() {
        System.out.println("关闭数据库");
    }
}
