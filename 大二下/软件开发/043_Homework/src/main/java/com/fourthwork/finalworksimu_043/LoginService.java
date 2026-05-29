package com.fourthwork.finalworksimu_043;

public class LoginService {
    public LoginService() {
    }

    public LoginResult getLoginResult(String uId, String uPw,String uCollage,String uDepartment)
    {
        System.out.println("LoginService:执行");
        System.out.println("LoginService:创建LoginDAO对象");
        LoginDAO lgDao=new LoginDAO();

        Login lg=lgDao.getLogin(uId,uPw,uCollage,uDepartment);//获取结果
        if(lg==null)
        {
            System.out.println("LoginService:.getResult("+uId+"): null");
        }
        return new LoginResult(lg);
    }
}
