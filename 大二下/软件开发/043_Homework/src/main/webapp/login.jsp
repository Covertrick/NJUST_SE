<%--
  Created by IntelliJ IDEA.
  User: 50884
  Date: 2024/5/6
  Time: 下午10:47
  To change this template use File | Settings | File Templates.
--%>
<%@ page contentType="text/html;charset=UTF-8" language="java" %>
<html>
<head>
    <title>Title</title>
</head>
<style>
    *{
        margin: 0;
        padding: 0;
    }
    body{
        display: flex;
        justify-content: center;
    }
    form{
        width: 400px;
    }
</style>
<script>
    function reloadCode()
    {
        var time=new Date().getTime();
        document.getElementById("safe_code_img").src="generate_code_image?d="+time;
    }
    function updateSelect(id)
    {
        var xi=document.getElementById("xi");
        xi.options.length=0;//清空现有选项
        if(id=="计算机科学与工程学院")
        {
            xi.options[xi.options.length]=new Option("软件工程","软件工程");
            xi.options[xi.options.length]=new Option("人工智能","人工智能");
            xi.options[xi.options.length]=new Option("计算机科学","计算机科学");
        }
        else if(id=="化工学院")
        {
            xi.options[xi.options.length]=new Option("化学系","化学系");
            xi.options[xi.options.length]=new Option("化学工程系","化学工程系");
            xi.options[xi.options.length]=new Option("高分子科学与工程系","高分子科学与工程系");
        }
    }
</script>
<body>
    <form action="loginservlet" method="post" style="margin-top: 100px">
        <div style="width: 80px;display: inline-block">用户名:</div><input type="text" name="uId"><div style="color: red;font-size: 12px;width: 120px;display: inline-block">${uusername_error}</div><br>
        <div style="width: 80px;display: inline-block">密码:</div><input type="text" name="uPw"><div style="color: red;font-size: 12px;width: 120px;display: inline-block">${uuserpwd_error}</div><br>
        <div style="width: 80px;display: inline-block">所在学院:</div>
                <select name="uSchool" id="xueyuan" onchange="updateSelect(this.value)">
                    <option value="计算机科学与工程学院">计算机科学与工程学院学院</option>
                    <option value="化工学院">化工学院</option>
                </select><br>
        <div style="width: 80px;display: inline-block">所在系:</div>
            <select name="uDepartment" id="xi">
                <option value="软件工程">软件工程</option>
                <option value="人工智能">人工智能</option>
                <option value="计算机科学">计算机科学</option>
            </select><br>
        <span style="width: 80px;display: inline-block">验证码:</span><input type="text" name="safe_code" style="width: 50px"><div style="color: red;font-size: 12px;width: 120px;display: inline-block">${ucheckcode_error}</div><br>
        <img alt="验证码" id="safe_code_img" src="generate_code_image"><a href="javascript:reloadCode()">看不清，换一张</a>
        <div style="display: flex;justify-content: center"><input type="submit" value="提交"></div>
    </form>
</body>
</html>
