package com.fourthwork.finalworksimu_043;

import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

import java.io.IOException;

@WebServlet("/loginservlet")
public class LoginController extends HttpServlet {
    @Override
    protected void service(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String uId=request.getParameter("uId");
        String uPw=request.getParameter("uPw");
        String uSchool=request.getParameter("uSchool");
        String udepartment=request.getParameter("uDepartment");
        System.out.println("LoginController:"+uId+" "+uPw+" 尝试登录");
        String ucode=request.getParameter("safe_code");
        if(uId.isEmpty()||uPw.isEmpty()||!ucode.equals(request.getSession().getAttribute("safeCode")))
        {
            if (uId.isEmpty())
            {
                System.out.println("LoginController:用户名为空");
                request.setAttribute("uusername_error", "用户名不能为空！");
            }
            if (uPw.isEmpty())
            {
                System.out.println("LoginController:密码为空");
                request.setAttribute("uuserpwd_error", "密码不能为空！");
            }
            if (ucode.isEmpty())
            {
                System.out.println("LoginController:验证码为空");
                request.setAttribute("ucheckcode_error", "验证码不能为空！");
            }
            else
            {
                System.out.println("LoginController:验证码错误");
                request.setAttribute("ucheckcode_error","验证码错误！");
            }

            request.getRequestDispatcher("login.jsp").forward(request,response);
            System.out.println("LoginController:未通过初级验证，不跳转");
        }
        else
        {
            System.out.println("输入正确，检查是否存在用户名及密码是否正确");
            LoginService lgservice=new LoginService();
            LoginResult lgResult=lgservice.getLoginResult(uId,uPw,uSchool,udepartment);
            if(lgResult.getLogin()==null)
            {
                System.out.println("LoginController:用户名或密码错误,跳转到loginFailure.jsp");
                request.getSession().setAttribute("log_error","用户名或密码错误！");
                response.sendRedirect("loginFailure.jsp");
            }
            else
            {
                System.out.println("LoginContorller:用户名与密码匹配，跳转到main.jsp");
                request.getSession().setAttribute("login",lgResult.getLogin());
                response.sendRedirect("main.jsp");
            }
        }
    }
}
