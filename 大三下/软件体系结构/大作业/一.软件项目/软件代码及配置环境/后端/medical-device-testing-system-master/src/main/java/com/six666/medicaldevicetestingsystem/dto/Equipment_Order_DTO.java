package com.six666.medicaldevicetestingsystem.dto;

import com.six666.medicaldevicetestingsystem.entity.UserAccount;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;
import java.util.List;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class Equipment_Order_DTO {
    int order_id;
    UserAccount user;
    String order_state;
    Date order_time;
    List<Equipment_Scheme_DTO> detail;
}
