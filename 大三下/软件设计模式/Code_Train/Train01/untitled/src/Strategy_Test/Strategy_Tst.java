package Strategy_Test;
interface Icalculator{
    public int calculate(String exp);
}
abstract class AbstractCalculator {

    public int[] split(String exp,String opt){
        String array[] = exp.split(opt);
        int arrayInt[] = new int[2];
        arrayInt[0] = Integer.parseInt(array[0]);
        arrayInt[1] = Integer.parseInt(array[1]);
        return arrayInt;
    }

    }
class Plus extends AbstractCalculator implements Icalculator{
    @Override
    public  int calculate(String exp){
        int arrayInt[] = split(exp,"\\+");
        return arrayInt[0]+arrayInt[1];
    }
}
public class Strategy_Tst {

    public static void main(String[] args) {
        String exp = "2+8";
        Icalculator cal = new Plus();
        int result = cal.calculate(exp);
        System.out.println(result);
    }
}