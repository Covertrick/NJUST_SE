package com.six666.medicaldevicetestingsystem.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class Authorize_DTO {
    int user_id;
    String examination_state;
}
