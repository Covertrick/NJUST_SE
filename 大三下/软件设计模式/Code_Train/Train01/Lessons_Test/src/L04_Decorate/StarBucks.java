
abstract class Beverage {
    String description = "Unknown Beverage";
    String size = "grande";  // 默认大小为 grande

    public String getDescription() {
        return description;
    }

    public String getSize() {
        return size;
    }

    public void setSize(String size) {
        this.size = size;
    }

    public abstract double cost();
}
class Espresso extends Beverage {
    public Espresso() {
        description = "Espresso";
    }

    public double cost() {
        double baseCost = 1.99;
        if (size.equals("tall")) {
            baseCost += 0.10;
        } else if (size.equals("venti")) {
            baseCost += 0.20;
        }
        return baseCost;
    }
}

class HouseBlend extends Beverage {
    public HouseBlend() {
        description = "House Blend Coffee";
    }

    public double cost() {
        double baseCost = 0.89;
        if (size.equals("tall")) {
            baseCost += 0.10;
        } else if (size.equals("venti")) {
            baseCost += 0.20;
        }
        return baseCost;
    }
}

class DarkRoast extends Beverage {
    public DarkRoast() {
        description = "Dark Roast Coffee";
    }

    public double cost() {
        double baseCost = 1.25;
        if (size.equals("tall")) {
            baseCost += 0.10;
        } else if (size.equals("venti")) {
            baseCost += 0.20;
        }
        return baseCost;
    }
}


abstract class CondimentDecorator extends Beverage {
    public abstract String getDescription();
}

class Mocha extends CondimentDecorator {
    Beverage beverage;

    public Mocha(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Mocha";
    }

    public double cost() {
        double mochaCost = 0.20;
        if (beverage.getSize().equals("tall")) {
            mochaCost = 0.10;
        } else if (beverage.getSize().equals("venti")) {
            mochaCost = 0.30;
        }
        return mochaCost + beverage.cost();
    }
}

class Whip extends CondimentDecorator {
    Beverage beverage;

    public Whip(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Whip";
    }

    public double cost() {
        double whipCost = 0.10;
        if (beverage.getSize().equals("tall")) {
            whipCost = 0.05;
        } else if (beverage.getSize().equals("venti")) {
            whipCost = 0.15;
        }
        return whipCost + beverage.cost();
    }
}

class Soy extends CondimentDecorator {
    Beverage beverage;

    public Soy(Beverage beverage) {
        this.beverage = beverage;
    }

    public String getDescription() {
        return beverage.getDescription() + ", Soy";
    }

    public double cost() {
        double soyCost = 0.15;
        if (beverage.getSize().equals("tall")) {
            soyCost = 0.10;
        } else if (beverage.getSize().equals("venti")) {
            soyCost = 0.20;
        }
        return soyCost + beverage.cost();
    }
}

public class StarBucks {
    public static void main(String[] args) {
        // 创建一杯 Espresso，设置大小为 tall，并添加 Mocha
        Beverage beverage1 = new Espresso();
        beverage1.setSize("tall");
        beverage1 = new Mocha(beverage1);
        System.out.println(beverage1.getDescription() + " $" + beverage1.cost());

        // 创建一杯 DarkRoast，设置大小为 venti，添加 Mocha 和 Whip
        Beverage beverage2 = new DarkRoast();
        beverage2.setSize("venti");
        beverage2 = new Mocha(beverage2);
        beverage2 = new Whip(beverage2);
        System.out.println(beverage2.getDescription() + " $" + beverage2.cost());

        // 创建一杯 HouseBlend，设置大小为 grande，添加 Soy 和 Mocha
        Beverage beverage3 = new HouseBlend();
        beverage3.setSize("grande");
        beverage3 = new Soy(beverage3);
        beverage3 = new Mocha(beverage3);
        System.out.println(beverage3.getDescription() + " $" + beverage3.cost());
    }
}
