public class Main {
    public static void main(String[] args) {
        TaskController controller = new TaskController();

        // 创建订单请求并处理
        double orderAmount = 100.0;
        String orderDetails = "Order details: Product XYZ, Quantity: 2, Price per unit: 50.0";

        // 使用标准税率和A4纸张打印收据
        controller.handleSaleRequest(orderAmount, orderDetails, new StandardTaxStrategy(), new A4ReceiptPrintStrategy());

        // 使用减免税率和A5纸张打印收据
        controller.handleSaleRequest(orderAmount, orderDetails, new ReducedTaxStrategy(), new A5ReceiptPrintStrategy());
    }
}
