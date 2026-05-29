package L02_Stratey;

// Tax Calculation Strategy (税收计算策略)
interface TaxCalculationStrategy {
    double calculateTax(double amount);
}

// 具体的税收计算策略
class USATaxCalculation implements TaxCalculationStrategy {
    public double calculateTax(double amount) {
        return amount * 0.07;  // 假设美国的税率为7%
    }
}

class CanadaTaxCalculation implements TaxCalculationStrategy {
    public double calculateTax(double amount) {
        return amount * 0.13;  // 假设加拿大的税率为13%
    }
}

class ChinaTaxCalculation implements TaxCalculationStrategy {
    public double calculateTax(double amount) {
        return amount * 0.05;  // 假设中国的税率为5%
    }
}

// Print Strategy (打印格式策略)
interface PrintStrategy {
    void printReceipt(String orderDetails);
}

// 具体的打印格式策略
class A4PrintStrategy implements PrintStrategy {
    public void printReceipt(String orderDetails) {
        System.out.println("A4格式打印：\n" + orderDetails);
    }
}

class B5PrintStrategy implements PrintStrategy {
    public void printReceipt(String orderDetails) {
        System.out.println("B5格式打印：\n" + orderDetails);
    }
}

class FixedTicketPrintStrategy implements PrintStrategy {
    public void printReceipt(String orderDetails) {
        System.out.println("固定票据打印：\n" + orderDetails);
    }
}

// Input Strategy (输入订单信息策略)
interface InputStrategy {
    String inputOrderDetails();
}

// 具体的输入方式策略
class BrowserInputStrategy implements InputStrategy {
    public String inputOrderDetails() {
        return "Browser输入: Laptop, 金额：1000";  // 假设通过浏览器输入订单
    }
}

class ClientInputStrategy implements InputStrategy {
    public String inputOrderDetails() {
        return "Client输入: Smartphone, 金额：500";  // 假设通过客户端输入订单
    }
}

// SalesOrder类
class SalesOrder {
    TaxCalculationStrategy taxCalculationStrategy;
    PrintStrategy printStrategy;
    InputStrategy inputStrategy;

    public SalesOrder(TaxCalculationStrategy taxStrategy, PrintStrategy printStrategy, InputStrategy inputStrategy) {
        this.taxCalculationStrategy = taxStrategy;
        this.printStrategy = printStrategy;
        this.inputStrategy = inputStrategy;
    }

    // 处理订单
    public void processOrder() {
        // 输入订单信息
        String orderDetails = inputStrategy.inputOrderDetails();
        System.out.println("订单详情: " + orderDetails);

        // 获取订单金额
        double amount = extractAmount(orderDetails);

        // 计算税额
        double tax = taxCalculationStrategy.calculateTax(amount);
        System.out.println("计算的税额: " + tax);

        // 打印收据
        printStrategy.printReceipt(orderDetails);
    }

    // 提取金额（假设金额是最后的数字）
    private double extractAmount(String orderDetails) {
        String[] parts = orderDetails.split("：");
        return Double.parseDouble(parts[1].trim());
    }
}

// 客户端代码（测试）
public class Tax_Test {
    public static void main(String[] args) {
        // 创建不同的策略
        TaxCalculationStrategy taxStrategy = new USATaxCalculation(); // 使用美国税收策略
        PrintStrategy printStrategy = new A4PrintStrategy(); // 使用A4打印格式
        InputStrategy inputStrategy = new BrowserInputStrategy(); // 使用浏览器输入

        // 创建销售订单实例
        SalesOrder salesOrder = new SalesOrder(taxStrategy, printStrategy, inputStrategy);
        salesOrder.processOrder(); // 处理订单

        // 测试不同的策略组合
        System.out.println("\n----- 切换策略 -----\n");

        taxStrategy = new CanadaTaxCalculation(); // 使用加拿大税收策略
        printStrategy = new B5PrintStrategy(); // 使用B5打印格式
        inputStrategy = new ClientInputStrategy(); // 使用客户端输入

        // 使用新的策略处理订单
        salesOrder = new SalesOrder(taxStrategy, printStrategy, inputStrategy);
        salesOrder.processOrder();
    }
}
