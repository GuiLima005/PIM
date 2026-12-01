
using Microsoft.Data.SqlClient;
using System.Data;
using System.Globalization;
using System.Text.Json.Serialization;
using System.Net.Mail;

var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

string connectionString =
    builder.Configuration.GetConnectionString("DefaultConnection")
    ?? throw new Exception("Connection string não configurada.");

app.MapGet("/", () => "API OdontoCompany funcionando!");

// ======================================
// PACIENTES - LISTAR
// ======================================

app.MapGet("/pacientes", async () =>
{
    var lista = new List<object>();

    await using var con = new SqlConnection(connectionString);
    await con.OpenAsync();

    var cmd = new SqlCommand(
        @"SELECT id_paciente, nome, cpf, telefone, email,
                 data_nascimento, endereco, data_cadastro
          FROM PACIENTE
          ORDER BY id_paciente", con);

    await using var reader = await cmd.ExecuteReaderAsync();

    while (await reader.ReadAsync())
    {
        lista.Add(new
        {
            idPaciente = reader.GetInt32(0),
            nome = reader.IsDBNull(1) ? "" : reader.GetString(1),
            cpf = reader.IsDBNull(2) ? "" : reader.GetString(2).Trim(),
            telefone = reader.IsDBNull(3) ? "" : reader.GetString(3),
            email = reader.IsDBNull(4) ? "" : reader.GetString(4),
            dataNascimento = reader.IsDBNull(5)
                ? null
                : reader.GetDateTime(5).ToString("yyyy-MM-dd"),
            endereco = reader.IsDBNull(6) ? "" : reader.GetString(6),
            dataCadastro = reader.IsDBNull(7)
                ? (DateTime?)null
                : reader.GetDateTime(7)
        });
    }

    return Results.Ok(lista);
});

// ======================================
// PACIENTES - CADASTRAR
// ======================================

app.MapPost("/pacientes", async (PacienteDto p) =>
{
    if (!ValidarPaciente(p, out string erro))
        return Results.BadRequest(erro);

    if (!DateTime.TryParseExact(
        p.DataNascimento,
        "yyyy-MM-dd",
        CultureInfo.InvariantCulture,
        DateTimeStyles.None,
        out DateTime nascimento))
    {
        return Results.BadRequest(
            "Data inválida. Utilize AAAA-MM-DD.");
    }

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"INSERT INTO PACIENTE
              (nome, cpf, telefone, email, data_nascimento, endereco)
              VALUES
              (@nome, @cpf, @telefone, @email, @data, @endereco);

              SELECT CAST(SCOPE_IDENTITY() AS INT);", con);

        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();
        cmd.Parameters.Add("@cpf", SqlDbType.Char, 11).Value = p.Cpf;
        cmd.Parameters.Add("@telefone", SqlDbType.VarChar, 20).Value = p.Telefone;
        cmd.Parameters.Add("@email", SqlDbType.VarChar, 100).Value = p.Email;
        cmd.Parameters.Add("@data", SqlDbType.Date).Value = nascimento.Date;
        cmd.Parameters.Add("@endereco", SqlDbType.VarChar, 200).Value = p.Endereco.Trim();

        int id = Convert.ToInt32(await cmd.ExecuteScalarAsync());

        return Results.Ok(new
        {
            mensagem = "Paciente cadastrado com sucesso!",
            idPaciente = id
        });
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cadastrar paciente: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PACIENTES - ATUALIZAR
// ======================================

app.MapPut("/pacientes/{id:int}", async (int id, PacienteDto p) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do paciente inválido.");

    if (!ValidarPaciente(p, out string erro))
        return Results.BadRequest(erro);

    if (!DateTime.TryParseExact(
        p.DataNascimento,
        "yyyy-MM-dd",
        CultureInfo.InvariantCulture,
        DateTimeStyles.None,
        out DateTime nascimento))
    {
        return Results.BadRequest(
            "Data inválida. Utilize AAAA-MM-DD.");
    }

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"UPDATE PACIENTE
              SET nome = @nome,
                  cpf = @cpf,
                  telefone = @telefone,
                  email = @email,
                  data_nascimento = @data,
                  endereco = @endereco
              WHERE id_paciente = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();
        cmd.Parameters.Add("@cpf", SqlDbType.Char, 11).Value = p.Cpf;
        cmd.Parameters.Add("@telefone", SqlDbType.VarChar, 20).Value = p.Telefone;
        cmd.Parameters.Add("@email", SqlDbType.VarChar, 100).Value = p.Email;
        cmd.Parameters.Add("@data", SqlDbType.Date).Value = nascimento.Date;
        cmd.Parameters.Add("@endereco", SqlDbType.VarChar, 200).Value = p.Endereco.Trim();

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Paciente não encontrado.");

        return Results.Ok("Paciente atualizado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar paciente: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PACIENTES - EXCLUIR
// ======================================

app.MapDelete("/pacientes/{id:int}", async (int id) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do paciente inválido.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            "DELETE FROM PACIENTE WHERE id_paciente = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Paciente não encontrado.");

        return Results.Ok("Paciente excluído com sucesso!");
    }
    catch (SqlException ex) when (ex.Number == 547)
    {
        return Results.Conflict(
            "Não é possível excluir o paciente porque existem agendamentos ou históricos vinculados a ele.");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao excluir paciente: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROFISSIONAIS - LISTAR
// ======================================

app.MapGet("/profissionais", async () =>
{
    var lista = new List<object>();

    await using var con = new SqlConnection(connectionString);
    await con.OpenAsync();

    var cmd = new SqlCommand(
        @"SELECT id_profissional, nome, especialidade, telefone, email
          FROM PROFISSIONAL
          ORDER BY id_profissional", con);

    await using var reader = await cmd.ExecuteReaderAsync();

    while (await reader.ReadAsync())
    {
        lista.Add(new
        {
            idProfissional = reader.GetInt32(0),
            nome = reader.IsDBNull(1) ? "" : reader.GetString(1),
            especialidade = reader.IsDBNull(2) ? "" : reader.GetString(2),
            telefone = reader.IsDBNull(3) ? "" : reader.GetString(3),
            email = reader.IsDBNull(4) ? "" : reader.GetString(4)
        });
    }

    return Results.Ok(lista);
});

// ======================================
// PROFISSIONAIS - CADASTRAR
// ======================================

app.MapPost("/profissionais", async (ProfissionalDto p) =>
{
    if (!ValidarProfissional(p, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"INSERT INTO PROFISSIONAL
              (nome, especialidade, telefone, email)
              VALUES
              (@nome, @especialidade, @telefone, @email);

              SELECT CAST(SCOPE_IDENTITY() AS INT);", con);

        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();
        cmd.Parameters.Add("@especialidade", SqlDbType.VarChar, 80).Value = p.Especialidade.Trim();
        cmd.Parameters.Add("@telefone", SqlDbType.VarChar, 20).Value = p.Telefone;
        cmd.Parameters.Add("@email", SqlDbType.VarChar, 100).Value = p.Email;

        int id = Convert.ToInt32(await cmd.ExecuteScalarAsync());

        return Results.Ok(new
        {
            mensagem = "Profissional cadastrado com sucesso!",
            idProfissional = id
        });
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cadastrar profissional: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROFISSIONAIS - ATUALIZAR
// ======================================

app.MapPut("/profissionais/{id:int}", async (int id, ProfissionalDto p) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do profissional inválido.");

    if (!ValidarProfissional(p, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"UPDATE PROFISSIONAL
              SET nome = @nome,
                  especialidade = @especialidade,
                  telefone = @telefone,
                  email = @email
              WHERE id_profissional = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();
        cmd.Parameters.Add("@especialidade", SqlDbType.VarChar, 80).Value = p.Especialidade.Trim();
        cmd.Parameters.Add("@telefone", SqlDbType.VarChar, 20).Value = p.Telefone;
        cmd.Parameters.Add("@email", SqlDbType.VarChar, 100).Value = p.Email;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Profissional não encontrado.");

        return Results.Ok("Profissional atualizado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar profissional: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROFISSIONAIS - EXCLUIR
// ======================================

app.MapDelete("/profissionais/{id:int}", async (int id) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do profissional inválido.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            "DELETE FROM PROFISSIONAL WHERE id_profissional = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Profissional não encontrado.");

        return Results.Ok("Profissional excluído com sucesso!");
    }
    catch (SqlException ex) when (ex.Number == 547)
    {
        return Results.Conflict(
            "Não é possível excluir o profissional porque existem agendamentos vinculados a ele.");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao excluir profissional: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROCEDIMENTOS - LISTAR
// ======================================

app.MapGet("/procedimentos", async () =>
{
    var lista = new List<object>();

    await using var con = new SqlConnection(connectionString);
    await con.OpenAsync();

    var cmd = new SqlCommand(
        @"SELECT id_procedimento, nome, descricao, duracao_minutos
          FROM PROCEDIMENTO
          ORDER BY id_procedimento", con);

    await using var reader = await cmd.ExecuteReaderAsync();

    while (await reader.ReadAsync())
    {
        lista.Add(new
        {
            idProcedimento = reader.GetInt32(0),
            nome = reader.GetString(1),
            descricao = reader.IsDBNull(2) ? "" : reader.GetString(2),
            duracaoMinutos = reader.IsDBNull(3)
                ? (int?)null
                : reader.GetInt32(3)
        });
    }

    return Results.Ok(lista);
});

// ======================================
// PROCEDIMENTOS - CADASTRAR
// ======================================

app.MapPost("/procedimentos", async (ProcedimentoDto p) =>
{
    if (!ValidarProcedimento(p, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"INSERT INTO PROCEDIMENTO
              (nome, descricao, duracao_minutos)
              VALUES
              (@nome, @descricao, @duracao);

              SELECT CAST(SCOPE_IDENTITY() AS INT);", con);

        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();

        cmd.Parameters.Add("@descricao", SqlDbType.VarChar, 300).Value =
            (object?)p.Descricao ?? DBNull.Value;

        cmd.Parameters.Add("@duracao", SqlDbType.Int).Value =
            (object?)p.DuracaoMinutos ?? DBNull.Value;

        int id = Convert.ToInt32(await cmd.ExecuteScalarAsync());

        return Results.Ok(new
        {
            mensagem = "Procedimento cadastrado com sucesso!",
            idProcedimento = id
        });
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cadastrar procedimento: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROCEDIMENTOS - ATUALIZAR
// ======================================

app.MapPut("/procedimentos/{id:int}", async (int id, ProcedimentoDto p) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do procedimento inválido.");

    if (!ValidarProcedimento(p, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            @"UPDATE PROCEDIMENTO
              SET nome = @nome,
                  descricao = @descricao,
                  duracao_minutos = @duracao
              WHERE id_procedimento = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@nome", SqlDbType.VarChar, 100).Value = p.Nome.Trim();

        cmd.Parameters.Add("@descricao", SqlDbType.VarChar, 300).Value =
            (object?)p.Descricao ?? DBNull.Value;

        cmd.Parameters.Add("@duracao", SqlDbType.Int).Value =
            (object?)p.DuracaoMinutos ?? DBNull.Value;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Procedimento não encontrado.");

        return Results.Ok("Procedimento atualizado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar procedimento: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// PROCEDIMENTOS - EXCLUIR
// ======================================

app.MapDelete("/procedimentos/{id:int}", async (int id) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do procedimento inválido.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            "DELETE FROM PROCEDIMENTO WHERE id_procedimento = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Procedimento não encontrado.");

        return Results.Ok("Procedimento excluído com sucesso!");
    }
    catch (SqlException ex) when (ex.Number == 547)
    {
        return Results.Conflict(
            "Não é possível excluir o procedimento porque existem agendamentos vinculados a ele.");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao excluir procedimento: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// AGENDAMENTOS - LISTAR
// ======================================

app.MapGet("/agendamentos", async () =>
{
    var lista = new List<object>();

    await using var con = new SqlConnection(connectionString);
    await con.OpenAsync();

    var cmd = new SqlCommand(
        @"SELECT id_agendamento, id_paciente, id_profissional,
                 id_procedimento, data_hora, status
          FROM AGENDAMENTO
          ORDER BY data_hora", con);

    await using var reader = await cmd.ExecuteReaderAsync();

    while (await reader.ReadAsync())
    {
        lista.Add(new
        {
            idAgendamento = reader.GetInt32(0),
            idPaciente = reader.GetInt32(1),
            idProfissional = reader.GetInt32(2),
            idProcedimento = reader.GetInt32(3),
            dataHora = reader.GetDateTime(4).ToString("yyyy-MM-ddTHH:mm:ss"),
            status = reader.IsDBNull(5) ? "" : reader.GetString(5)
        });
    }

    return Results.Ok(lista);
});

// ======================================
// AGENDAMENTOS - CADASTRAR
// ======================================


app.MapPost("/agendamentos", async (AgendamentoDto p) =>
{
    // Verifica se os IDs são válidos.
    if (p.IdPaciente <= 0 ||
        p.IdProfissional <= 0 ||
        p.IdProcedimento <= 0)
    {
        return Results.BadRequest("Informe IDs válidos para paciente, profissional e procedimento.");
    }

    // Valida a data e o horário.
    if (string.IsNullOrWhiteSpace(p.DataHora) ||
        !DateTime.TryParseExact(
            p.DataHora,
            new[] { "dd/MM/yyyy HH:mm", "yyyy-MM-ddTHH:mm:ss", "yyyy-MM-ddTHH:mm" },
            CultureInfo.InvariantCulture,
            DateTimeStyles.None,
            out DateTime dataHora))
    {
        return Results.BadRequest("Data e horário inválidos. Utilize DD/MM/AAAA HH:MM.");
    }

    // Impede agendamentos em datas passadas.
    if (dataHora <= DateTime.Now)
    {
        return Results.BadRequest("Não é possível realizar agendamentos em datas ou horários passados.");
    }

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        // Verifica se o paciente já possui agendamento no mesmo horário.
        var verificarPaciente = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_paciente = @idPaciente
              AND data_hora = @dataHora
              AND status IN ('Agendado', 'Confirmado')", con);

        verificarPaciente.Parameters.Add("@idPaciente", SqlDbType.Int).Value = p.IdPaciente;
        verificarPaciente.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;

        int conflitoPaciente = (int)await verificarPaciente.ExecuteScalarAsync();

        if (conflitoPaciente > 0)
        {
            return Results.Conflict(
                "Este paciente já possui um agendamento nesse dia e horário.");
        }

        // Verifica se o profissional já possui agendamento no mesmo horário.
        var verificarProfissional = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_profissional = @idProfissional
              AND data_hora = @dataHora
              AND status IN ('Agendado', 'Confirmado')", con);

        verificarProfissional.Parameters.Add("@idProfissional", SqlDbType.Int).Value = p.IdProfissional;
        verificarProfissional.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;

        int conflitoProfissional = (int)await verificarProfissional.ExecuteScalarAsync();

        if (conflitoProfissional > 0)
        {
            return Results.Conflict(
                "Este profissional já possui um agendamento nesse dia e horário.");
        }

        // Insere o novo agendamento.
        var cmd = new SqlCommand(
            @"INSERT INTO AGENDAMENTO
              (id_paciente, id_profissional, id_procedimento, data_hora, status)
              VALUES
              (@idPaciente, @idProfissional, @idProcedimento, @dataHora, @status)", con);

        cmd.Parameters.Add("@idPaciente", SqlDbType.Int).Value = p.IdPaciente;
        cmd.Parameters.Add("@idProfissional", SqlDbType.Int).Value = p.IdProfissional;
        cmd.Parameters.Add("@idProcedimento", SqlDbType.Int).Value = p.IdProcedimento;
        cmd.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;
        cmd.Parameters.Add("@status", SqlDbType.VarChar, 20).Value = "Agendado";

        await cmd.ExecuteNonQueryAsync();

        return Results.Ok("Agendamento cadastrado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cadastrar agendamento: " + ex.Message,
            statusCode: 500);
    }
});


// ======================================
// AGENDAMENTOS - ATUALIZAR DADOS
// ======================================


app.MapPut("/agendamentos/{id:int}", async (int id, AgendamentoDto p) =>
{
    // Verifica se o ID do agendamento é válido.
    if (id <= 0)
        return Results.BadRequest("ID do agendamento inválido.");

    // Verifica se os IDs relacionados são válidos.
    if (p.IdPaciente <= 0 ||
        p.IdProfissional <= 0 ||
        p.IdProcedimento <= 0)
    {
        return Results.BadRequest("Informe IDs válidos para paciente, profissional e procedimento.");
    }

    // Valida a data e o horário.
    if (string.IsNullOrWhiteSpace(p.DataHora) ||
        !DateTime.TryParseExact(
            p.DataHora,
            new[] { "dd/MM/yyyy HH:mm", "yyyy-MM-ddTHH:mm:ss", "yyyy-MM-ddTHH:mm" },
            CultureInfo.InvariantCulture,
            DateTimeStyles.None,
            out DateTime dataHora))
    {
        return Results.BadRequest("Data e horário inválidos. Utilize DD/MM/AAAA HH:MM.");
    }

    // Impede agendamentos em datas passadas.
    if (dataHora <= DateTime.Now)
    {
        return Results.BadRequest("Não é possível realizar agendamentos em datas ou horários passados.");
    }

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        // Verifica se o agendamento existe.
        var verificar = new SqlCommand(
            @"SELECT status
              FROM AGENDAMENTO
              WHERE id_agendamento = @id", con);

        verificar.Parameters.Add("@id", SqlDbType.Int).Value = id;

        object? statusAtual = await verificar.ExecuteScalarAsync();

        if (statusAtual == null || statusAtual == DBNull.Value)
            return Results.NotFound("Agendamento não encontrado.");

        // Impede a edição de agendamentos já realizados.
        string status = statusAtual.ToString()!;

        if (status != "Agendado" && status != "Confirmado")
        {
            return Results.BadRequest(
                "Não é possível atualizar um agendamento que já foi realizado.");
        }

        // Verifica se o paciente possui outro agendamento no mesmo horário.
        // O próprio agendamento que está sendo atualizado é ignorado.
        var verificarPaciente = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_paciente = @idPaciente
              AND data_hora = @dataHora
              AND id_agendamento <> @id
              AND status IN ('Agendado', 'Confirmado')", con);

        verificarPaciente.Parameters.Add("@idPaciente", SqlDbType.Int).Value = p.IdPaciente;
        verificarPaciente.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;
        verificarPaciente.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int conflitoPaciente = (int)await verificarPaciente.ExecuteScalarAsync();

        if (conflitoPaciente > 0)
        {
            return Results.Conflict(
                "Este paciente já possui outro agendamento nesse dia e horário.");
        }

        // Verifica se o profissional possui outro agendamento no mesmo horário.
        var verificarProfissional = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_profissional = @idProfissional
              AND data_hora = @dataHora
              AND id_agendamento <> @id
              AND status IN ('Agendado', 'Confirmado')", con);

        verificarProfissional.Parameters.Add("@idProfissional", SqlDbType.Int).Value = p.IdProfissional;
        verificarProfissional.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;
        verificarProfissional.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int conflitoProfissional = (int)await verificarProfissional.ExecuteScalarAsync();

        if (conflitoProfissional > 0)
        {
            return Results.Conflict(
                "Este profissional já possui outro agendamento nesse dia e horário.");
        }

        // Atualiza os dados do agendamento.
        var cmd = new SqlCommand(
            @"UPDATE AGENDAMENTO
              SET id_paciente = @idPaciente,
                  id_profissional = @idProfissional,
                  id_procedimento = @idProcedimento,
                  data_hora = @dataHora
              WHERE id_agendamento = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@idPaciente", SqlDbType.Int).Value = p.IdPaciente;
        cmd.Parameters.Add("@idProfissional", SqlDbType.Int).Value = p.IdProfissional;
        cmd.Parameters.Add("@idProcedimento", SqlDbType.Int).Value = p.IdProcedimento;
        cmd.Parameters.Add("@dataHora", SqlDbType.DateTime2).Value = dataHora;

        await cmd.ExecuteNonQueryAsync();

        return Results.Ok("Agendamento atualizado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar agendamento: " + ex.Message,
            statusCode: 500);
    }
});


// ======================================
// AGENDAMENTOS - CONFIRMAR / REALIZAR
// ======================================


app.MapPut("/agendamentos/{id:int}/status",
    async (int id, StatusAgendamentoDto dados) =>
{
    // Verifica se o ID é válido.
    if (id <= 0)
        return Results.BadRequest("ID do agendamento inválido.");

    // Padroniza o status informado.
    string? novoStatus = dados.Status?.Trim().ToLowerInvariant() switch
    {
        "confirmado" => "Confirmado",
        "realizado" => "Realizado",
        _ => null
    };

    // Verifica se o status informado é permitido.
    if (novoStatus == null)
        return Results.BadRequest(
            "Informe Confirmado ou Realizado. Para cancelar, utilize DELETE.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        // Consulta o status atual do agendamento.
        var consultar = new SqlCommand(
            @"SELECT status
              FROM AGENDAMENTO
              WHERE id_agendamento = @id", con);

        consultar.Parameters.Add("@id", SqlDbType.Int).Value = id;

        object? atual = await consultar.ExecuteScalarAsync();

        // Verifica se o agendamento existe.
        if (atual == null || atual == DBNull.Value)
            return Results.NotFound("Agendamento não encontrado.");

        string statusAtual = atual.ToString()!;

        // Verifica se a mudança de status segue a ordem permitida.
        bool transicaoValida =
            (statusAtual == "Agendado" && novoStatus == "Confirmado") ||
            (statusAtual == "Confirmado" && novoStatus == "Realizado");

        if (!transicaoValida)
        {
            if (statusAtual == "Agendado" && novoStatus == "Realizado")
            {
                return Results.BadRequest(
                    "Não é possível marcar como Realizado sem antes confirmar o agendamento.");
            }

            return Results.BadRequest(
                $"Não é possível alterar o status atual '{statusAtual}' para '{novoStatus}'.");
        }

        // Atualiza o status no banco de dados.
        var cmd = new SqlCommand(
            @"UPDATE AGENDAMENTO
              SET status = @status
              WHERE id_agendamento = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@status", SqlDbType.VarChar, 20).Value = novoStatus;

        int linhas = await cmd.ExecuteNonQueryAsync();

        // Verifica se a atualização foi realizada.
        if (linhas == 0)
            return Results.Problem(
                "Não foi possível atualizar o status do agendamento.",
                statusCode: 500);

        return Results.Ok(
            $"Agendamento atualizado para {novoStatus}.");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar status: " + ex.Message,
            statusCode: 500);
    }
});


// ======================================
// AGENDAMENTOS - CANCELAR / EXCLUIR
// ======================================

app.MapDelete("/agendamentos/{id:int}", async (int id) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do agendamento inválido.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            "DELETE FROM AGENDAMENTO WHERE id_agendamento = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Agendamento não encontrado.");

        return Results.Ok("Agendamento cancelado!");
    }
    catch (SqlException ex) when (ex.Number == 547)
    {
        return Results.Conflict(
            "Não é possível excluir este agendamento porque existem históricos vinculados a ele.");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cancelar agendamento: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// HISTÓRICO - LISTAR
// ======================================

app.MapGet("/historico", async () =>
{
    var lista = new List<object>();

    await using var con = new SqlConnection(connectionString);
    await con.OpenAsync();

    var cmd = new SqlCommand(
        @"SELECT id_historico, id_paciente, id_agendamento,
                 descricao, data_registro
          FROM HISTORICO
          ORDER BY id_historico", con);

    await using var reader = await cmd.ExecuteReaderAsync();

    while (await reader.ReadAsync())
    {
        lista.Add(new
        {
            idHistorico = reader.GetInt32(0),
            idPaciente = reader.GetInt32(1),
            idAgendamento = reader.GetInt32(2),
            descricao = reader.IsDBNull(3) ? "" : reader.GetString(3),
            dataRegistro = reader.GetDateTime(4)
        });
    }

    return Results.Ok(lista);
});

// ======================================
// HISTÓRICO - CADASTRAR
// ======================================

app.MapPost("/historico", async (HistoricoDto h) =>
{
    if (!ValidarHistorico(h, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var validar = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_agendamento = @agendamento
              AND id_paciente = @paciente
              AND status = 'Realizado'", con);

        validar.Parameters.Add("@agendamento", SqlDbType.Int).Value = h.IdAgendamento;
        validar.Parameters.Add("@paciente", SqlDbType.Int).Value = h.IdPaciente;

        int existe = Convert.ToInt32(await validar.ExecuteScalarAsync());

        if (existe == 0)
        {
            return Results.BadRequest(
                "O agendamento não existe, não pertence ao paciente ou ainda não foi realizado.");
        }

        var cmd = new SqlCommand(
            @"INSERT INTO HISTORICO
              (id_paciente, id_agendamento, descricao)
              VALUES
              (@paciente, @agendamento, @descricao);

              SELECT CAST(SCOPE_IDENTITY() AS INT);", con);

        cmd.Parameters.Add("@paciente", SqlDbType.Int).Value = h.IdPaciente;
        cmd.Parameters.Add("@agendamento", SqlDbType.Int).Value = h.IdAgendamento;
        cmd.Parameters.Add("@descricao", SqlDbType.VarChar, 500).Value = h.Descricao.Trim();

        int id = Convert.ToInt32(await cmd.ExecuteScalarAsync());

        return Results.Ok(new
        {
            mensagem = "Histórico cadastrado com sucesso!",
            idHistorico = id
        });
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao cadastrar histórico: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// HISTÓRICO - ATUALIZAR
// ======================================

app.MapPut("/historico/{id:int}", async (int id, HistoricoDto h) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do histórico inválido.");

    if (!ValidarHistorico(h, out string erro))
        return Results.BadRequest(erro);

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var validar = new SqlCommand(
            @"SELECT COUNT(*)
              FROM AGENDAMENTO
              WHERE id_agendamento = @agendamento
              AND id_paciente = @paciente
              AND status = 'Realizado'", con);

        validar.Parameters.Add("@agendamento", SqlDbType.Int).Value = h.IdAgendamento;
        validar.Parameters.Add("@paciente", SqlDbType.Int).Value = h.IdPaciente;

        int existe = Convert.ToInt32(await validar.ExecuteScalarAsync());

        if (existe == 0)
        {
            return Results.BadRequest(
                "O agendamento não existe, não pertence ao paciente ou ainda não foi realizado.");
        }

        var cmd = new SqlCommand(
            @"UPDATE HISTORICO
              SET id_paciente = @paciente,
                  id_agendamento = @agendamento,
                  descricao = @descricao
              WHERE id_historico = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;
        cmd.Parameters.Add("@paciente", SqlDbType.Int).Value = h.IdPaciente;
        cmd.Parameters.Add("@agendamento", SqlDbType.Int).Value = h.IdAgendamento;
        cmd.Parameters.Add("@descricao", SqlDbType.VarChar, 500).Value = h.Descricao.Trim();

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Histórico não encontrado.");

        return Results.Ok("Histórico atualizado com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao atualizar histórico: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// HISTÓRICO - EXCLUIR
// ======================================

app.MapDelete("/historico/{id:int}", async (int id) =>
{
    if (id <= 0)
        return Results.BadRequest("ID do histórico inválido.");

    try
    {
        await using var con = new SqlConnection(connectionString);
        await con.OpenAsync();

        var cmd = new SqlCommand(
            "DELETE FROM HISTORICO WHERE id_historico = @id", con);

        cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

        int linhas = await cmd.ExecuteNonQueryAsync();

        if (linhas == 0)
            return Results.NotFound("Histórico não encontrado.");

        return Results.Ok("Histórico excluído com sucesso!");
    }
    catch (SqlException ex)
    {
        return Results.Problem(
            "Erro ao excluir histórico: " + ex.Message,
            statusCode: 500);
    }
});

// ======================================
// FUNÇÕES AUXILIARES DE VALIDAÇÃO
// ======================================

// Valida telefone brasileiro com DDD.
static bool ValidarTelefone(string? telefone)
{
    if (string.IsNullOrWhiteSpace(telefone))
        return false;

    string numeros = new string(
        telefone.Where(char.IsDigit).ToArray()
    );

    return numeros.Length == 10 || numeros.Length == 11;
}

// Valida a estrutura básica de um endereço de e-mail.
static bool ValidarEmail(string? email)
{
    if (string.IsNullOrWhiteSpace(email))
        return false;

    if (email.Length > 100)
        return false;

    if (email.Any(char.IsWhiteSpace))
        return false;

    try
    {
        var endereco = new MailAddress(email);

        return endereco.Address == email &&
               email.Contains('.') &&
               email.LastIndexOf('.') > email.IndexOf('@');
    }
    catch
    {
        return false;
    }
}

// ======================================
// VALIDAR PACIENTE
// ======================================

static bool ValidarPaciente(PacienteDto p, out string erro)
{
    erro = "";

    if (string.IsNullOrWhiteSpace(p.Nome))
        erro = "O nome é obrigatório.";

    else if (p.Nome.Length > 100)
        erro = "O nome deve ter no máximo 100 caracteres.";

    else if (string.IsNullOrWhiteSpace(p.Cpf))
        erro = "O CPF é obrigatório.";

    else if (p.Cpf.Length != 11 || !p.Cpf.All(char.IsDigit))
        erro = "O CPF deve conter exatamente 11 dígitos numéricos.";

    else if (!ValidarTelefone(p.Telefone))
        erro = "Telefone inválido. Informe 10 ou 11 dígitos com DDD.";

    else if (!ValidarEmail(p.Email))
        erro = "E-mail inválido. Informe um endereço de e-mail válido.";

    else if (string.IsNullOrWhiteSpace(p.DataNascimento))
        erro = "A data de nascimento é obrigatória.";

    else if (string.IsNullOrWhiteSpace(p.Endereco))
        erro = "O endereço é obrigatório.";

    else if (p.Endereco.Length > 200)
        erro = "O endereço deve ter no máximo 200 caracteres.";

    return erro == "";
}

// ======================================
// VALIDAR PROFISSIONAL
// ======================================

static bool ValidarProfissional(
    ProfissionalDto p,
    out string erro)
{
    erro = "";

    if (string.IsNullOrWhiteSpace(p.Nome))
        erro = "O nome é obrigatório.";

    else if (p.Nome.Length > 100)
        erro = "O nome deve ter no máximo 100 caracteres.";

    else if (string.IsNullOrWhiteSpace(p.Especialidade))
        erro = "A especialidade é obrigatória.";

    else if (p.Especialidade.Length > 80)
        erro = "A especialidade deve ter no máximo 80 caracteres.";

    else if (!ValidarTelefone(p.Telefone))
        erro = "Telefone inválido. Informe 10 ou 11 dígitos com DDD.";

    else if (!ValidarEmail(p.Email))
        erro = "E-mail inválido. Informe um endereço de e-mail válido.";

    return erro == "";
}

// ======================================
// VALIDAR PROCEDIMENTO
// ======================================


static bool ValidarProcedimento(
    ProcedimentoDto p,
    out string erro)
{
    erro = "";

    if (string.IsNullOrWhiteSpace(p.Nome))
        erro = "O nome do procedimento é obrigatório.";

    else if (p.Nome.Length > 100)
        erro = "O nome deve ter no máximo 100 caracteres.";

    else if (!string.IsNullOrWhiteSpace(p.Descricao) &&
             p.Descricao.Length > 300)
        erro = "A descrição deve ter no máximo 300 caracteres.";

    else if (!p.DuracaoMinutos.HasValue)
        erro = "A duração do procedimento é obrigatória.";

    else if (p.DuracaoMinutos.Value <= 0 ||
             p.DuracaoMinutos.Value > 99)
        erro = "A duração deve ser um valor entre 1 e 99 minutos.";

    return erro == "";
}


// ======================================
// VALIDAR AGENDAMENTO
// ======================================

static bool ValidarAgendamento(
    AgendamentoDto a,
    out string erro)
{
    erro = "";

    if (a.IdPaciente <= 0)
        erro = "Informe um ID de paciente válido.";

    else if (a.IdProfissional <= 0)
        erro = "Informe um ID de profissional válido.";

    else if (a.IdProcedimento <= 0)
        erro = "Informe um ID de procedimento válido.";

    else if (string.IsNullOrWhiteSpace(a.DataHora))
        erro = "A data e a hora são obrigatórias.";

    return erro == "";
}

// ======================================
// VALIDAR HISTÓRICO
// ======================================

static bool ValidarHistorico(
    HistoricoDto h,
    out string erro)
{
    erro = "";

    if (h.IdPaciente <= 0)
        erro = "Informe um ID de paciente válido.";

    else if (h.IdAgendamento <= 0)
        erro = "Informe um ID de agendamento válido.";

    else if (string.IsNullOrWhiteSpace(h.Descricao))
        erro = "A descrição do histórico é obrigatória.";

    else if (h.Descricao.Length > 500)
        erro = "A descrição deve ter no máximo 500 caracteres.";

    return erro == "";
}

// ======================================
// VERIFICAR SE UM REGISTRO EXISTE
// ======================================

static async Task<bool> ExisteRegistro(
    SqlConnection con,
    string tabela,
    string coluna,
    int id)
{
    var cmd = new SqlCommand(
        $"SELECT COUNT(*) FROM {tabela} WHERE {coluna} = @id",
        con);

    cmd.Parameters.Add("@id", SqlDbType.Int).Value = id;

    int quantidade = Convert.ToInt32(
        await cmd.ExecuteScalarAsync()
    );

    return quantidade > 0;
}

app.Run();


// ======================================
// MODELOS DE DADOS (DTOs)
// ======================================

record PacienteDto(
    string Nome,
    string Cpf,
    string Telefone,
    string Email,
    [property: JsonPropertyName("dataNascimento")]
    string DataNascimento,
    string Endereco
);

record ProfissionalDto(
    string Nome,
    string Especialidade,
    string Telefone,
    string Email
);

record ProcedimentoDto(
    string Nome,
    string? Descricao,
    [property: JsonPropertyName("duracaoMinutos")]
    int? DuracaoMinutos
);

record AgendamentoDto(
    int IdPaciente,
    int IdProfissional,
    int IdProcedimento,
    string DataHora
);

record StatusAgendamentoDto(
    string Status
);

record HistoricoDto(
    int IdPaciente,
    int IdAgendamento,
    string Descricao
);

