package com.six666.medicaldevicetestingsystem.dto;

import com.six666.medicaldevicetestingsystem.entity.UserAccount;
import lombok.Data;

import java.util.Date;
import java.util.List;

@Data
public class UserAccount_time_DTO {
    private List<UserAccount> userAccountList;
    private Date date;
}
