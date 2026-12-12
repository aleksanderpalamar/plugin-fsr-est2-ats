float PredictResidual(float detail, float activity, float gradient) {
    float magnitude = abs(detail);
    float prediction = 0.0f;
    prediction += 0.018845700f * max(0.0f, 0.153654917f * magnitude
        + -0.011421823f * activity + 0.029407209f * gradient + 0.028723430f);
    prediction += -0.115533524f * max(0.0f, -0.543268975f * magnitude
        + -0.449929810f * activity + -0.529806021f * gradient + -0.105856894f);
    prediction += -0.115218476f * max(0.0f, 1.277272960f * magnitude
        + -0.004282518f * activity + 0.109468004f * gradient + -0.212738121f);
    prediction += 0.114142725f * max(0.0f, 0.685667138f * magnitude
        + 0.437982366f * activity + -0.111342992f * gradient + 0.064243673f);
    prediction += -0.185288228f * max(0.0f, -1.221292414f * magnitude
        + 0.438468587f * activity + 0.069652632f * gradient + 0.004193182f);
    prediction += -0.018035350f * max(0.0f, -0.802152557f * magnitude
        + 0.413834697f * activity + -0.408991162f * gradient + -0.017941819f);
    prediction += 0.050261277f * max(0.0f, 0.350422779f * magnitude
        + 0.174010137f * activity + 0.466020292f * gradient + 0.008560174f);
    prediction += -0.796112281f * max(0.0f, 0.835748930f * magnitude
        + -1.138660444f * activity + 0.093456477f * gradient + 0.013459078f);
    float correction = min(min(magnitude, 0.04f), max(0.0f, prediction));
    return detail < 0.0f ? -correction : correction;
}
