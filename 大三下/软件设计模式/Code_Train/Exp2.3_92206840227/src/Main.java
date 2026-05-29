public class Main {
    public static void main(String[] args) {
        // 创建接收者
        TV tv = new TV();

        // 创建具体命令
        Command turnOn = new TurnOnCommand(tv);
        Command turnOff = new TurnOffCommand(tv);
        Command changeChannel = new ChangeChannelCommand(tv);

        // 创建遥控器并设置命令
        RemoteControl remote = new RemoteControl();

        // 开机
        remote.setCommand(turnOn);
        remote.pressButton();

        // 切换频道
        remote.setCommand(changeChannel);
        remote.pressButton();

        // 关机
        remote.setCommand(turnOff);
        remote.pressButton();
    }
}
