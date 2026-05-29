package L04_Decorate;

abstract class Beverage {
    String description = "Unknown Beverage";

    public String getDescription() {
        return description;
    }

    public abstract double cost();
}

// 装饰者类
abstract class CondimentDecorator extends Beverage {
    public abstract String getDescription();
}

// 具体的咖啡类型：Espresso
class Espresso extends Beverage {
    public Espresso() {
        description = "Espresso";
    }

    public double cost() {
        return 1.99;  // Espresso的基础价格
    }
}

// 具体的咖啡类型：HouseBlend
class HouseBlend extends Beverage {
    public HouseBlend() {
        description = "House Blend Coffee";
    }

    public double cost() {
        return 0.89;  // HouseBlend的基础价格
    }
}

// 具体的咖啡类型：DarkRoast
class DarkRoast extends Beverage {
    public DarkRoast() {
        description = "Dark Roast Coffee";
    }

    public double cost() {
        return 1.25;  // DarkRoast的基础价格
    }
}

// 具体的装饰者：Mocha
class Mocha extends CondimentDecorator {
    Beverage beverage;

    public Mocha(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Mocha";
    }

    public double cost() {
        return 0.20 + beverage.cost();  // Mocha的附加费用
    }
}

// 具体的装饰者：Whip
class Whip extends CondimentDecorator {
    Beverage beverage;

    public Whip(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Whip";
    }

    public double cost() {
        return 0.10 + beverage.cost();  // Whip的附加费用
    }
}

// 具体的装饰者：Soy
class Soy extends CondimentDecorator {
    Beverage beverage;

    public Soy(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Soy";
    }

    public double cost() {
        return 0.15 + beverage.cost();  // Soy的附加费用
    }
}

public class Beverage_Test {
    public static void main(String[] args) {
        // 订购一杯Espresso
        Beverage beverage1 = new Espresso();
        System.out.println(beverage1.getDescription() + " $" + beverage1.cost());

        // 订购一杯DarkRoast，添加双倍摩卡和奶泡
        Beverage beverage2 = new DarkRoast();
        beverage2 = new Mocha(beverage2);  // 第一次添加Mocha
        beverage2 = new Mocha(beverage2);  // 第二次添加Mocha
        beverage2 = new Whip(beverage2);   // 添加Whip
        System.out.println(beverage2.getDescription() + " $" + beverage2.cost());

        // 订购一杯HouseBlend，添加Soy，Mocha和Whip
        Beverage beverage3 = new HouseBlend();
        beverage3 = new Soy(beverage3);    // 添加Soy
        beverage3 = new Mocha(beverage3);  // 添加Mocha
        beverage3 = new Whip(beverage3);   // 添加Whip
        System.out.println(beverage3.getDescription() + " $" + beverage3.cost());
    }
}
