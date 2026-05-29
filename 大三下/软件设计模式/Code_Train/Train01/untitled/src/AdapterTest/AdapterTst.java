package AdapterTest;
class Source{

    public void method1(){
        System.out.println("This is original method!");
    }
}
interface Targetable{
    public void method1();
    public void method2();
}

class Adapter extends Source implements Targetable{
    @Override
    public void method2(){
        System.out.println("This is the targetable method!");
    }
}

class Wrapper implements Targetable {

    private Source source;

    public Wrapper(Source source){
        this.source = source;
    }
    @Override
    public void method2() {
        System.out.println("this is the targetable method!");
    }

    @Override
    public void method1() {
        source.method1();
    }
}
public class AdapterTst {

    public static void main(String[] args) {
        Source source = new Source();
        Targetable target = new Wrapper(source);
        target.method1();
        target.method2();
    }
}
