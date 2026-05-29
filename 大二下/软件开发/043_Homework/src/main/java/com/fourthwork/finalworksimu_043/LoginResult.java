package com.fourthwork.finalworksimu_043;

public class LoginResult {
    private Login login;
    public LoginResult()
    {
        login=null;
    }
    public LoginResult(Login lg) {
        this.login=lg;
    }

    public Login getLogin() {
        return login;
    }

    public void setLogin(Login login) {
        this.login = login;
    }
}
