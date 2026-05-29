package Abstract_Factory;

import java.util.ArrayList;
import java.util.List;

class SendBuilder{
    private List<Sender> list = new ArrayList<Sender>();
    public void produceMailSender(int count){
        for(int i = 0;i<count;i++){
            list.add(new mailSender());
            System.out.println("现在是MailSender:"+i);
        }
    }
    public void produceSnsSender(int count){
        for(int i=0; i<count; i++){
            list.add(new snsSender());
            System.out.println("现在是SnsSender:"+i);
        }
    }
}
public class Builder {
    public static void main(String[] args){
        SendBuilder builder = new SendBuilder();
        builder.produceMailSender(10);
    }
}
